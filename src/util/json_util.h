#pragma once

#include <map>
#include <string>
#include <vector>

namespace ascensionlogs::json {

std::string Escape(const std::string& s);
std::string Stringify(const std::map<std::string, std::string>& obj);
std::string StringifyArray(const std::vector<std::string>& items);

std::map<std::string, std::string> ParseObject(const std::string& text);
std::string GetString(const std::map<std::string, std::string>& obj,
                      const std::string& key,
                      const std::string& default_value = "");

}  // namespace ascensionlogs::json
