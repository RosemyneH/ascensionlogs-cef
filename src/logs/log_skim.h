#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace ascensionlogs {

struct LogSkimResult {
  bool ok = false;
  std::string day;
  std::string zone;
  std::vector<std::string> bosses;
  std::vector<std::string> players;
  std::string error;
};

LogSkimResult SkimCombatLog(const std::filesystem::path& path);

}  // namespace ascensionlogs
