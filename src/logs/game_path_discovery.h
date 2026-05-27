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
  std::vector<LogFileInfo> log_files;
  std::filesystem::path latest_log;
  bool found = false;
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
  bool IsCombatLogName(const std::filesystem::path& name) const;
  void ScanLogsDir(const std::filesystem::path& logs_dir, InstallInfo& info);
  void SearchForCombatLogs(const std::filesystem::path& root,
                           int max_depth,
                           InstallInfo& info);
};

}  // namespace ascensionlogs
