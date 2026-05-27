#include "logs/game_path_discovery.h"

#include "util/paths.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>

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

bool GamePathDiscovery::IsCombatLogName(const fs::path& name) const {
  const auto stem = name.string();
  return stem == "WoWCombatLog.txt" ||
         (stem.rfind("WoWCombatLog", 0) == 0 && name.extension() == ".txt");
}

void GamePathDiscovery::ScanLogsDir(const fs::path& logs_dir, InstallInfo& info) {
  std::error_code ec;
  if (!fs::is_directory(logs_dir, ec)) {
    return;
  }
  for (const auto& entry : fs::directory_iterator(logs_dir, ec)) {
    if (ec || !entry.is_regular_file()) {
      continue;
    }
    if (!IsCombatLogName(entry.path().filename())) {
      continue;
    }
    LogFileInfo file;
    file.path = entry.path();
    file.size = entry.file_size(ec);
    file.mtime = entry.last_write_time(ec);
    info.log_files.push_back(file);
  }
  if (!info.log_files.empty()) {
    auto best = std::max_element(
        info.log_files.begin(), info.log_files.end(),
        [](const LogFileInfo& a, const LogFileInfo& b) { return a.mtime < b.mtime; });
    info.latest_log = best->path;
    info.logs_dir = logs_dir;
    info.found = true;
    if (info.game_root.empty()) {
      info.game_root = logs_dir.parent_path();
    }
  }
}

void GamePathDiscovery::SearchForCombatLogs(const fs::path& root,
                                            int max_depth,
                                            InstallInfo& info) {
  std::error_code ec;
  if (!fs::exists(root, ec)) {
    return;
  }
  struct Item {
    fs::path path;
    int depth;
  };
  std::vector<Item> stack{{root, 0}};
  while (!stack.empty() && !info.found) {
    auto current = stack.back();
    stack.pop_back();
    if (current.depth > max_depth) {
      continue;
    }
    for (const auto& entry : fs::directory_iterator(current.path, ec)) {
      if (ec) {
        continue;
      }
      if (entry.is_directory()) {
        const auto name = entry.path().filename().string();
        if (name == "node_modules" || name == ".git" || name == "Cache") {
          continue;
        }
        stack.push_back({entry.path(), current.depth + 1});
        continue;
      }
      if (entry.is_regular_file() && IsCombatLogName(entry.path().filename())) {
        ScanLogsDir(entry.path().parent_path(), info);
        if (info.found) {
          return;
        }
      }
    }
  }
}

InstallInfo GamePathDiscovery::Discover() {
  InstallInfo info;
  std::vector<fs::path> game_candidates;

  if (!override_logs_dir_.empty()) {
    ScanLogsDir(override_logs_dir_, info);
    if (info.found) {
      return info;
    }
  }

  if (!override_game_root_.empty()) {
    AddCandidate(game_candidates, override_game_root_);
    AddCandidate(game_candidates, override_game_root_ / "Logs");
  }

#if !defined(_WIN32)
  AddCandidate(game_candidates, paths::ReadSymlinkTarget(
                                    fs::path(paths::HomeDir()) / ".config" /
                                    "projectascension"));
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
  AddCandidate(game_candidates, fs::path(paths::HomeDir()) / "Games");
  AddCandidate(game_candidates, fs::path(paths::HomeDir()) / ".local" / "share" /
                                    "lutris" / "runners");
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
    ScanLogsDir(game / "Logs", info);
    if (info.found) {
      info.game_root = game;
      return info;
    }
    SearchForCombatLogs(game, 4, info);
    if (info.found) {
      info.game_root = game;
      return info;
    }
  }

#if !defined(_WIN32)
  SearchForCombatLogs(fs::path(paths::HomeDir()) / "Games", 5, info);
#endif

  return info;
}

}  // namespace ascensionlogs
