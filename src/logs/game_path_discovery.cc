#include "logs/game_path_discovery.h"

#include "util/paths.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

namespace ascensionlogs {

namespace fs = std::filesystem;

GamePathDiscovery::GamePathDiscovery(fs::path override_game_root,
                                     fs::path override_logs_dir)
    : override_game_root_(std::move(override_game_root)),
      override_logs_dir_(std::move(override_logs_dir)) {}

void GamePathDiscovery::AddCandidate(std::vector<fs::path>& candidates,
                                     const fs::path& path) {
  if (path.empty()) {
    return;
  }
  std::error_code ec;
  if (!fs::exists(path, ec)) {
    return;
  }
  const auto canonical = fs::weakly_canonical(path, ec);
  const fs::path use = ec ? path : canonical;
  if (std::find(candidates.begin(), candidates.end(), use) == candidates.end()) {
    candidates.push_back(use);
  }
}

bool GamePathDiscovery::HasAscensionExecutable(const fs::path& game_root) {
  std::error_code ec;
  return fs::exists(game_root / "Ascension.exe", ec);
}

bool GamePathDiscovery::HasWowExecutable(const fs::path& game_root) {
  std::error_code ec;
  return fs::exists(game_root / "Wow.exe", ec);
}

bool GamePathDiscovery::IsCombatLogFile(const fs::path& filename) const {
  const auto name = filename.string();
  if (name.empty() || name.front() == '.') {
    return false;
  }
  if (filename.extension() != ".txt") {
    return false;
  }
  return name.find("WoWCombatLog") != std::string::npos;
}

void GamePathDiscovery::AppendLogFile(const fs::path& path, InstallInfo& info) {
  std::error_code ec;
  if (!fs::is_regular_file(path, ec)) {
    return;
  }
  if (!IsCombatLogFile(path.filename())) {
    return;
  }
  const auto canonical = fs::weakly_canonical(path, ec);
  const fs::path use = ec ? path : canonical;
  for (const auto& existing : info.log_files) {
    if (existing.path == use) {
      return;
    }
  }
  LogFileInfo file;
  file.path = use;
  file.size = fs::file_size(use, ec);
  file.mtime = fs::last_write_time(use, ec);
  info.log_files.push_back(file);
  info.found = true;
  if (info.logs_dir.empty()) {
    info.logs_dir = use.parent_path();
  }
  if (use.parent_path().filename() == "CombatLogs") {
    info.combat_logs_dir = use.parent_path();
  }
}

void GamePathDiscovery::ScanCombatLogsDir(const fs::path& combat_logs_dir,
                                          InstallInfo& info) {
  std::error_code ec;
  if (!fs::is_directory(combat_logs_dir, ec)) {
    return;
  }
  for (const auto& entry : fs::directory_iterator(combat_logs_dir, ec)) {
    if (ec || !entry.is_regular_file()) {
      continue;
    }
    AppendLogFile(entry.path(), info);
  }
  if (!info.log_files.empty() && info.combat_logs_dir.empty()) {
    info.combat_logs_dir = combat_logs_dir;
    info.logs_dir = combat_logs_dir;
  }
}

void GamePathDiscovery::ScanGameLogsDir(const fs::path& logs_dir, InstallInfo& info) {
  std::error_code ec;
  if (!fs::is_directory(logs_dir, ec)) {
    return;
  }
  for (const auto& entry : fs::directory_iterator(logs_dir, ec)) {
    if (ec || !entry.is_regular_file()) {
      continue;
    }
    AppendLogFile(entry.path(), info);
  }
}

void GamePathDiscovery::FindCombatLogFilesOnSystem(InstallInfo& info) {
#if !defined(_WIN32)
  const std::string home = paths::HomeDir();
  const std::string cmd =
      "find '" + home + "/.local/share/Steam' '" + home + "/Games' -name "
      "'*WoWCombatLog*.txt' 2>/dev/null";
  FILE* pipe = popen(cmd.c_str(), "r");
  if (!pipe) {
    return;
  }
  std::array<char, 4096> buf{};
  while (fgets(buf.data(), static_cast<int>(buf.size()), pipe)) {
    std::string line(buf.data());
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
      line.pop_back();
    }
    if (!line.empty()) {
      AppendLogFile(fs::path(line), info);
    }
  }
  pclose(pipe);
#else
  std::vector<fs::path> roots;
  if (const char* local = std::getenv("LOCALAPPDATA")) {
    roots.emplace_back(local);
  }
  if (const char* pf = std::getenv("ProgramFiles")) {
    roots.emplace_back(pf);
  }
  if (const char* pf86 = std::getenv("ProgramFiles(x86)")) {
    roots.emplace_back(pf86);
  }
  for (const auto& root : roots) {
    struct Item {
      fs::path path;
      int depth;
    };
    std::vector<Item> stack{{root, 0}};
    std::error_code ec;
    while (!stack.empty()) {
      auto current = stack.back();
      stack.pop_back();
      if (current.depth > 12) {
        continue;
      }
      for (const auto& entry : fs::directory_iterator(
               current.path, fs::directory_options::skip_permission_denied, ec)) {
        if (ec) {
          ec.clear();
          continue;
        }
        if (entry.is_regular_file(ec) && IsCombatLogFile(entry.path().filename())) {
          AppendLogFile(entry.path(), info);
        } else if (entry.is_directory(ec)) {
          const auto name = entry.path().filename().string();
          if (!ShouldPruneSearchDir(name)) {
            stack.push_back({entry.path(), current.depth + 1});
          }
        }
      }
    }
  }
#endif
}

void GamePathDiscovery::FinalizeInfo(InstallInfo& info) {
  if (!info.found || info.log_files.empty()) {
    info.latest_log.clear();
    return;
  }
  auto best = std::max_element(
      info.log_files.begin(), info.log_files.end(),
      [](const LogFileInfo& a, const LogFileInfo& b) { return a.mtime < b.mtime; });
  info.latest_log = best->path;
  if (info.game_root.empty() && !info.logs_dir.empty()) {
    info.game_root = info.logs_dir.parent_path().parent_path();
  }
}

bool GamePathDiscovery::TryGameRoot(const fs::path& game_root, InstallInfo& info) {
  std::error_code ec;
  if (!fs::is_directory(game_root, ec)) {
    return false;
  }

  const bool has_ascension = HasAscensionExecutable(game_root);
  const bool has_wow = HasWowExecutable(game_root);
  const bool has_exe = has_ascension || has_wow;
  info.game_root = game_root;
  info.validated = has_ascension;
  info.log_files.clear();
  info.combat_logs_dir.clear();

  const fs::path logs_dir = game_root / "Logs";
  ScanCombatLogsDir(logs_dir / "CombatLogs", info);
  ScanGameLogsDir(logs_dir, info);

  if (!info.found) {
    if (!has_exe) {
      return false;
    }
    info.message =
        "Game install found. Combat logs are written to Logs/ as WoWCombatLog .txt files.";
    return true;
  }

  FinalizeInfo(info);
  if (!has_ascension) {
    info.needs_setup = true;
    info.message = has_wow
                        ? "Only Wow.exe found here (not Ascension.exe). "
                          "Point to your Steam ascension-live folder."
                        : "Found combat logs but Ascension.exe was not found in this folder. "
                          "Confirm your game install path.";
  }
  return true;
}

namespace {

int PathPreferenceScore(const fs::path& game_root) {
  const auto path = game_root.string();
  if (path.find("ascension-live") != std::string::npos) {
    return 5000;
  }
  if (path.find("Ascension Launcher") != std::string::npos) {
    return 2000;
  }
  return 0;
}

}  // namespace

int GamePathDiscovery::InstallScore(const InstallInfo& info) {
  int score = PathPreferenceScore(info.game_root);
  if (info.validated) {
    score += 20000;
  } else if (!info.game_root.empty()) {
    std::error_code ec;
    if (fs::exists(info.game_root / "Wow.exe", ec)) {
      score += 2000;
    }
  }
  if (info.found) {
    score += 500 + static_cast<int>(info.log_files.size());
  }
  return score;
}

bool GamePathDiscovery::IsBetterInstall(const InstallInfo& candidate,
                                        const InstallInfo& current) {
  return InstallScore(candidate) > InstallScore(current);
}

bool GamePathDiscovery::ShouldPruneSearchDir(const std::string& name) {
  static constexpr std::array<const char*, 8> kPrune = {
      "node_modules", ".git", "Cache", ".cache", "shadercache",
      "common",       "dist", "build"};
  for (const char* skip : kPrune) {
    if (name == skip) {
      return true;
    }
  }
  return false;
}

void GamePathDiscovery::WalkForAscensionExe(const fs::path& root,
                                            int max_depth,
                                            std::vector<fs::path>& candidates) {
  std::error_code ec;
  if (!fs::exists(root, ec)) {
    return;
  }

  struct Item {
    fs::path path;
    int depth;
  };
  std::vector<Item> stack{{root, 0}};
  while (!stack.empty()) {
    auto current = stack.back();
    stack.pop_back();
    if (current.depth > max_depth) {
      continue;
    }

    for (const auto& entry : fs::directory_iterator(
             current.path, fs::directory_options::skip_permission_denied, ec)) {
      if (ec) {
        ec.clear();
        continue;
      }
      if (entry.is_symlink(ec)) {
        continue;
      }
      if (entry.is_regular_file(ec) && entry.path().filename() == "Ascension.exe") {
        AddCandidate(candidates, entry.path().parent_path());
        continue;
      }
      if (!entry.is_directory(ec)) {
        continue;
      }
      const auto name = entry.path().filename().string();
      if (ShouldPruneSearchDir(name)) {
        continue;
      }
      stack.push_back({entry.path(), current.depth + 1});
    }
  }
}

#if !defined(_WIN32)
void GamePathDiscovery::FindAscensionExeWithSystemFind(
    std::vector<fs::path>& candidates) {
  const std::string home = paths::HomeDir();
  const std::string cmd =
      "find '" + home + "/.local/share/Steam' '" + home + "/Games' -name "
      "'Ascension.exe' 2>/dev/null";
  FILE* pipe = popen(cmd.c_str(), "r");
  if (!pipe) {
    return;
  }
  std::array<char, 4096> buf{};
  while (fgets(buf.data(), static_cast<int>(buf.size()), pipe)) {
    std::string line(buf.data());
    while (!line.empty() && (line.back() == '\n' || line.back() == '\r')) {
      line.pop_back();
    }
    if (line.empty()) {
      continue;
    }
    fs::path exe(line);
    if (exe.filename() == "Ascension.exe") {
      AddCandidate(candidates, exe.parent_path());
    }
  }
  pclose(pipe);
}
#endif

#if defined(_WIN32)
void GamePathDiscovery::CollectWindowsSteamCandidates(
    std::vector<fs::path>& candidates) {
  const fs::path rel_ascension_live =
      fs::path("drive_c") / "Program Files" / "Ascension Launcher" / "resources" /
      "ascension-live";
  const fs::path rel_launcher =
      fs::path("drive_c") / "Program Files" / "Ascension Launcher";

  std::vector<fs::path> steam_roots;
  if (const char* pf86 = std::getenv("ProgramFiles(x86)")) {
    steam_roots.emplace_back(fs::path(pf86) / "Steam" / "steamapps");
  }
  if (const char* pf = std::getenv("ProgramFiles")) {
    steam_roots.emplace_back(fs::path(pf) / "Steam" / "steamapps");
  }

  for (const auto& steamapps : steam_roots) {
    const fs::path compat = steamapps / "compatdata";
    std::error_code ec;
    if (!fs::is_directory(compat, ec)) {
      continue;
    }
    for (const auto& entry : fs::directory_iterator(compat, ec)) {
      if (ec || !entry.is_directory()) {
        continue;
      }
      AddCandidate(candidates, entry.path() / rel_ascension_live);
      AddCandidate(candidates, entry.path() / rel_launcher);
    }
    WalkForAscensionExe(steamapps, 6, candidates);
  }
}
#endif

void GamePathDiscovery::FindAscensionExeRoots(std::vector<fs::path>& candidates) {
#if !defined(_WIN32)
  FindAscensionExeWithSystemFind(candidates);
  const std::string home = paths::HomeDir();
  WalkForAscensionExe(fs::path(home) / ".local" / "share" / "Steam", 14, candidates);
  WalkForAscensionExe(fs::path(home) / "Games", 10, candidates);
#else
  CollectWindowsSteamCandidates(candidates);
  if (const char* local = std::getenv("LOCALAPPDATA")) {
    WalkForAscensionExe(fs::path(local), 10, candidates);
  }
  if (const char* pf = std::getenv("ProgramFiles")) {
    WalkForAscensionExe(fs::path(pf), 8, candidates);
  }
  if (const char* pf86 = std::getenv("ProgramFiles(x86)")) {
    WalkForAscensionExe(fs::path(pf86), 8, candidates);
  }
#endif
}

#if !defined(_WIN32)
void GamePathDiscovery::CollectSteamProtonCandidates(
    std::vector<fs::path>& candidates) {
  const fs::path compat_root =
      fs::path(paths::HomeDir()) / ".local" / "share" / "Steam" / "steamapps" /
      "compatdata";
  std::error_code ec;
  if (!fs::is_directory(compat_root, ec)) {
    return;
  }

  const fs::path rel_ascension_live =
      fs::path("drive_c") / "Program Files" / "Ascension Launcher" / "resources" /
      "ascension-live";
  const fs::path rel_launcher =
      fs::path("drive_c") / "Program Files" / "Ascension Launcher";

  for (const auto& entry : fs::directory_iterator(compat_root, ec)) {
    if (ec || !entry.is_directory()) {
      continue;
    }
    const fs::path prefix = entry.path();
    AddCandidate(candidates, prefix / rel_ascension_live);
    AddCandidate(candidates, prefix / rel_launcher);
  }
}
#endif

void GamePathDiscovery::SearchForGameRoots(const fs::path& root,
                                           int max_depth,
                                           InstallInfo& info) {
  std::error_code ec;
  if (!fs::exists(root, ec)) {
    return;
  }
  if (TryGameRoot(root, info) && info.validated) {
    return;
  }

  struct Item {
    fs::path path;
    int depth;
  };
  std::vector<Item> stack{{root, 0}};
  while (!stack.empty()) {
    if (info.found && info.validated) {
      return;
    }
    auto current = stack.back();
    stack.pop_back();
    if (current.depth > max_depth) {
      continue;
    }
    if (current.depth > 0 &&
        (HasAscensionExecutable(current.path) || HasWowExecutable(current.path))) {
      if (TryGameRoot(current.path, info)) {
        return;
      }
    }
    for (const auto& entry : fs::directory_iterator(current.path, ec)) {
      if (ec || !entry.is_directory()) {
        continue;
      }
      const auto name = entry.path().filename().string();
      if (name == "node_modules" || name == ".git" || name == "Cache" ||
          name == ".wine" || name == "drive_c") {
        continue;
      }
      stack.push_back({entry.path(), current.depth + 1});
    }
  }
}

InstallInfo GamePathDiscovery::Discover() {
  InstallInfo best;
  std::vector<fs::path> game_candidates;

  FindAscensionExeRoots(game_candidates);

#if !defined(_WIN32)
  CollectSteamProtonCandidates(game_candidates);
#endif
  if (!override_game_root_.empty() &&
      (HasAscensionExecutable(override_game_root_) ||
       !HasWowExecutable(override_game_root_))) {
    AddCandidate(game_candidates, override_game_root_);
  }

  if (!override_logs_dir_.empty()) {
    std::error_code ec;
    if (fs::is_directory(override_logs_dir_, ec)) {
      if (override_logs_dir_.filename() == "CombatLogs") {
        AddCandidate(game_candidates, override_logs_dir_.parent_path().parent_path());
      } else {
        AddCandidate(game_candidates, override_logs_dir_);
      }
    }
  }

#if !defined(_WIN32)
  AddCandidate(game_candidates, paths::ReadSymlinkTarget(
                                    fs::path(paths::HomeDir()) / ".config" /
                                    "projectascension"));
  AddCandidate(game_candidates, fs::path(paths::HomeDir()) / "Games" / "client");
  AddCandidate(game_candidates, fs::path(paths::HomeDir()) / "Games");

  const fs::path lutris_games =
      fs::path(paths::HomeDir()) / ".config" / "lutris" / "games";
  std::error_code ec;
  if (fs::is_directory(lutris_games, ec)) {
    for (const auto& entry : fs::directory_iterator(lutris_games, ec)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".yml") {
        continue;
      }
      std::ifstream in(entry.path());
      std::string line;
      while (std::getline(in, line)) {
        const std::string game_dir = "game_dir:";
        const std::string working_dir = "working_dir:";
        std::string value;
        if (line.find(game_dir) == 0) {
          value = line.substr(game_dir.size());
        } else if (line.find(working_dir) == 0) {
          value = line.substr(working_dir.size());
        } else {
          continue;
        }
        while (!value.empty() && (value.front() == ' ' || value.front() == '"')) {
          value.erase(value.begin());
        }
        while (!value.empty() && (value.back() == ' ' || value.back() == '"')) {
          value.pop_back();
        }
        if (!value.empty()) {
          AddCandidate(game_candidates, value);
        }
      }
    }
  }
#else
  AddCandidate(game_candidates, "C:/Program Files/Ascension Launcher");
  AddCandidate(game_candidates, "C:/Program Files (x86)/Ascension Launcher");
  if (const char* local = std::getenv("LOCALAPPDATA")) {
    AddCandidate(game_candidates, fs::path(local) / "Ascension Launcher");
  }
  if (const char* prog = std::getenv("ProgramFiles")) {
    AddCandidate(game_candidates, fs::path(prog) / "Ascension Launcher");
  }
#endif

  for (const auto& game : game_candidates) {
    InstallInfo trial;
    if (!TryGameRoot(game, trial)) {
      continue;
    }
    if (IsBetterInstall(trial, best)) {
      best = std::move(trial);
    }
    if (best.validated && best.found) {
      break;
    }
  }

#if !defined(_WIN32)
  InstallInfo search;
  SearchForGameRoots(fs::path(paths::HomeDir()) / "Games", 5, search);
  if (IsBetterInstall(search, best)) {
    best = std::move(search);
  }
#endif

  FindCombatLogFilesOnSystem(best);
  if (!best.log_files.empty()) {
    FinalizeInfo(best);
  }

  if (best.validated) {
    best.needs_setup = false;
    if (!best.found && best.message.empty()) {
      best.message =
          "Ascension.exe found. Play with combat logging to create Logs/*WoWCombatLog*.txt.";
    }
  } else if (!best.found) {
    best.needs_setup = true;
    best.message =
        "Could not find Ascension.exe on this system. Paste the folder that contains "
        "Ascension.exe (from: find ~/.local/share/Steam ~/Games -name Ascension.exe).";
  } else {
    best.needs_setup = true;
    best.message =
        "Combat logs found here but Ascension.exe is not in this folder. "
        "Use the ascension-live directory from your Steam install.";
  }

  return best;
}

}  // namespace ascensionlogs
