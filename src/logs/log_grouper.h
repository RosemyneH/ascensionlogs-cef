#pragma once

#include "logs/game_path_discovery.h"

#include <string>
#include <vector>

namespace ascensionlogs {

struct LogDayGroup {
  std::string day;
  std::vector<LogFileInfo> files;
};

class LogGrouper {
 public:
  static std::vector<LogDayGroup> GroupByDay(const std::vector<LogFileInfo>& files);
  static std::string DayKey(const std::filesystem::file_time_type& mtime);
};

}  // namespace ascensionlogs
