#include "logs/log_grouper.h"

#include <algorithm>
#include <chrono>
#include <map>
#include <sstream>
#include <iomanip>

namespace ascensionlogs {

namespace fs = std::filesystem;

std::string LogGrouper::DayKey(const fs::file_time_type& mtime) {
  using clock = std::chrono::system_clock;
  const auto sctp = std::chrono::time_point_cast<clock::duration>(
      mtime - fs::file_time_type::clock::now() + clock::now());
  const std::time_t t = clock::to_time_t(sctp);
  std::tm tm{};
#if defined(_WIN32)
  localtime_s(&tm, &t);
#else
  localtime_r(&t, &tm);
#endif
  std::ostringstream out;
  out << std::put_time(&tm, "%Y-%m-%d");
  return out.str();
}

std::vector<LogDayGroup> LogGrouper::GroupByDay(const std::vector<LogFileInfo>& files) {
  std::map<std::string, LogDayGroup> groups;
  for (const auto& file : files) {
    const std::string day = DayKey(file.mtime);
    auto& group = groups[day];
    group.day = day;
    group.files.push_back(file);
  }
  std::vector<LogDayGroup> result;
  result.reserve(groups.size());
  for (auto& [_, group] : groups) {
    std::sort(group.files.begin(), group.files.end(),
              [](const LogFileInfo& a, const LogFileInfo& b) { return a.mtime > b.mtime; });
    result.push_back(std::move(group));
  }
  std::sort(result.begin(), result.end(),
            [](const LogDayGroup& a, const LogDayGroup& b) { return a.day > b.day; });
  return result;
}

}  // namespace ascensionlogs
