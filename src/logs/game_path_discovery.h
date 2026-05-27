#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace ascensionlogs {

struct LogFileInfo {
  std::filesystem::path path;
  std::uintmax_t size = 0;
  std::filesystem::file_time_type mtime{};
};

struct InstallInfo {
  std::filesystem::path game_root;
  std::filesystem::path logs_dir;
  std::filesystem::path combat_logs_dir;
  std::vector<LogFileInfo> log_files;
  std::filesystem::path latest_log;
  bool found = false;
  bool validated = false;
  bool needs_setup = false;
  std::string message;
};

class GamePathDiscovery {
 public:
  explicit GamePathDiscovery(std::filesystem::path override_game_root = {},
                             std::filesystem::path override_logs_dir = {});

  InstallInfo Discover();

 private:
  std::filesystem::path override_game_root_;
  std::filesystem::path override_logs_dir_;

  void AddCandidate(std::vector<std::filesystem::path>& candidates,
                    const std::filesystem::path& path);
  static bool HasAscensionExecutable(const std::filesystem::path& game_root);
  static bool HasWowExecutable(const std::filesystem::path& game_root);
  static bool ShouldPruneSearchDir(const std::string& name);
  void FindAscensionExeRoots(std::vector<std::filesystem::path>& candidates);
  void WalkForAscensionExe(const std::filesystem::path& root,
                           int max_depth,
                           std::vector<std::filesystem::path>& candidates);
#if !defined(_WIN32)
  void FindAscensionExeWithSystemFind(std::vector<std::filesystem::path>& candidates);
#endif
#if defined(_WIN32)
  void CollectWindowsSteamCandidates(std::vector<std::filesystem::path>& candidates);
#endif
  bool IsCombatLogFile(const std::filesystem::path& filename) const;
  void AppendLogFile(const std::filesystem::path& path, InstallInfo& info);
  void ScanCombatLogsDir(const std::filesystem::path& combat_logs_dir,
                         InstallInfo& info);
  void ScanGameLogsDir(const std::filesystem::path& logs_dir, InstallInfo& info);
  void FindCombatLogFilesOnSystem(InstallInfo& info);
  bool TryGameRoot(const std::filesystem::path& game_root, InstallInfo& info);
  static int InstallScore(const InstallInfo& info);
  static bool IsBetterInstall(const InstallInfo& candidate, const InstallInfo& current);
#if !defined(_WIN32)
  void CollectSteamProtonCandidates(std::vector<std::filesystem::path>& candidates);
#endif
  void SearchForGameRoots(const std::filesystem::path& root,
                          int max_depth,
                          InstallInfo& info);
  void FinalizeInfo(InstallInfo& info);
};

}  // namespace ascensionlogs
