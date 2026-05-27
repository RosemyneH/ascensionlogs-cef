#include "logs/log_skim.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <regex>
#include <unordered_set>

namespace ascensionlogs {

namespace {

constexpr size_t kMaxReadBytes = 3 * 1024 * 1024;

std::string DayFromFilename(const std::filesystem::path& path) {
  static const std::regex kDay(R"((\d{4}-\d{2}-\d{2}))");
  std::smatch match;
  const auto name = path.filename().string();
  if (std::regex_search(name, match, kDay)) {
    return match[1].str();
  }
  return {};
}

std::string DayFromLine(const std::string& line) {
  static const std::regex kStamp(R"(^(\d{1,2}/\d{1,2}/\d{4}))");
  std::smatch match;
  if (std::regex_search(line, match, kStamp)) {
    const auto slash = match[1].str();
    const auto m1 = slash.find('/');
    const auto m2 = slash.find('/', m1 + 1);
    if (m1 != std::string::npos && m2 != std::string::npos) {
      return slash.substr(m2 + 1) + "-" + slash.substr(0, m1) + "-" +
             slash.substr(m1 + 1, m2 - m1 - 1);
    }
  }
  return {};
}

std::vector<std::string> QuotedFields(const std::string& line) {
  std::vector<std::string> out;
  size_t i = 0;
  while (i < line.size()) {
    const auto start = line.find('"', i);
    if (start == std::string::npos) {
      break;
    }
    const auto end = line.find('"', start + 1);
    if (end == std::string::npos) {
      break;
    }
    out.emplace_back(line.substr(start + 1, end - start - 1));
    i = end + 1;
  }
  return out;
}

bool LooksLikePlayerFlag(const std::string& token) {
  if (token.size() < 3 || token[0] != '0' || token[1] != 'x') {
    return false;
  }
  const unsigned long value = std::strtoul(token.c_str(), nullptr, 16);
  return value == 0x511 || value == 0x512 || value == 0x514 || value == 0x10511 ||
         value == 0x40514 || value == 0x40512;
}

bool LooksLikeBossFlag(const std::string& token) {
  if (token.size() < 3 || token[0] != '0' || token[1] != 'x') {
    return false;
  }
  const unsigned long value = std::strtoul(token.c_str(), nullptr, 16);
  return value == 0xa48 || value == 0xa28 || value == 0x48a;
}

bool IsNoiseName(const std::string& name) {
  if (name.empty() || name == "nil") {
    return true;
  }
  const auto lower = name.find("Totem") != std::string::npos ||
                     name.find("Trap") != std::string::npos ||
                     name.find("Image") != std::string::npos;
  return lower;
}

void ParseLine(const std::string& line,
               std::string& zone,
               std::unordered_set<std::string>& bosses,
               std::unordered_set<std::string>& players) {
  const auto event_pos = line.find("  ");
  if (event_pos == std::string::npos) {
    return;
  }
  const auto event = line.substr(event_pos + 2);
  const auto comma = event.find(',');
  if (comma == std::string::npos) {
    return;
  }
  const auto event_name = event.substr(0, comma);
  const auto fields = QuotedFields(event);

  if (event_name == "ZONE_CHANGE" && fields.size() >= 2) {
    zone = fields.back();
    return;
  }

  if (event_name == "ENCOUNTER_START" && fields.size() >= 1) {
    if (!fields[0].empty()) {
      bosses.insert(fields[0]);
    }
    return;
  }

  if (event_name == "ENCOUNTER_END" && fields.size() >= 1) {
    if (!fields[0].empty()) {
      bosses.insert(fields[0]);
    }
    return;
  }

  if (event_name == "UNIT_DIED") {
    const auto payload = event.substr(comma + 1);
    const auto q = QuotedFields(payload);
    if (q.size() >= 2) {
      const auto& name = q[1];
      if (!IsNoiseName(name)) {
        size_t flag_pos = payload.rfind(",0x");
        if (flag_pos != std::string::npos) {
          const auto flag_end = payload.find(',', flag_pos + 1);
          const auto flag =
              payload.substr(flag_pos + 1, flag_end == std::string::npos
                                                ? std::string::npos
                                                : flag_end - flag_pos - 1);
          if (LooksLikeBossFlag(flag)) {
            bosses.insert(name);
          }
        }
      }
    }
  }

  size_t pos = 0;
  while ((pos = event.find(",0x000000000", pos)) != std::string::npos) {
    const auto name_start = event.find('"', pos);
    if (name_start == std::string::npos) {
      break;
    }
    const auto name_end = event.find('"', name_start + 1);
    if (name_end == std::string::npos) {
      break;
    }
    const std::string name = event.substr(name_start + 1, name_end - name_start - 1);
    const auto flag_start = event.find(",0x", name_end);
    if (flag_start != std::string::npos) {
      const auto flag_end = event.find(',', flag_start + 1);
      const auto flag = event.substr(flag_start + 1,
                                     flag_end == std::string::npos ? std::string::npos
                                                                   : flag_end - flag_start - 1);
      if (LooksLikePlayerFlag(flag) && !IsNoiseName(name)) {
        players.insert(name);
      }
    }
    pos = name_end + 1;
  }
}

}  // namespace

LogSkimResult SkimCombatLog(const std::filesystem::path& path) {
  LogSkimResult result;
  std::error_code ec;
  if (!std::filesystem::is_regular_file(path, ec)) {
    result.error = "Log file not found";
    return result;
  }

  result.day = DayFromFilename(path);

  std::ifstream in(path, std::ios::binary);
  if (!in) {
    result.error = "Could not open log file";
    return result;
  }

  std::string zone;
  std::unordered_set<std::string> bosses;
  std::unordered_set<std::string> players;

  std::string line;
  size_t bytes = 0;
  while (bytes < kMaxReadBytes && std::getline(in, line)) {
    bytes += line.size() + 1;
    if (result.day.empty()) {
      result.day = DayFromLine(line);
    }
    ParseLine(line, zone, bosses, players);
  }

  result.zone = zone.empty() ? "Unknown zone" : zone;
  result.bosses.assign(bosses.begin(), bosses.end());
  result.players.assign(players.begin(), players.end());
  std::sort(result.bosses.begin(), result.bosses.end());
  std::sort(result.players.begin(), result.players.end());
  result.ok = true;
  return result;
}

}  // namespace ascensionlogs
