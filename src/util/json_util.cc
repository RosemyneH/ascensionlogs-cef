#include "util/json_util.h"

#include <sstream>

namespace ascensionlogs::json {

std::string Escape(const std::string& s) {
  std::ostringstream out;
  out << '"';
  for (char c : s) {
    switch (c) {
      case '"':
        out << "\\\"";
        break;
      case '\\':
        out << "\\\\";
        break;
      case '\n':
        out << "\\n";
        break;
      case '\r':
        out << "\\r";
        break;
      case '\t':
        out << "\\t";
        break;
      default:
        out << c;
        break;
    }
  }
  out << '"';
  return out.str();
}

std::string Stringify(const std::map<std::string, std::string>& obj) {
  std::ostringstream out;
  out << '{';
  bool first = true;
  for (const auto& [k, v] : obj) {
    if (!first) {
      out << ',';
    }
    first = false;
    out << Escape(k) << ':' << Escape(v);
  }
  out << '}';
  return out.str();
}

std::string StringifyArray(const std::vector<std::string>& items) {
  std::ostringstream out;
  out << '[';
  for (size_t i = 0; i < items.size(); ++i) {
    if (i > 0) {
      out << ',';
    }
    out << Escape(items[i]);
  }
  out << ']';
  return out.str();
}

std::map<std::string, std::string> ParseObject(const std::string& text) {
  std::map<std::string, std::string> result;
  size_t i = 0;
  auto skip_ws = [&]() {
    while (i < text.size() && (text[i] == ' ' || text[i] == '\n' || text[i] == '\r' ||
                              text[i] == '\t')) {
      ++i;
    }
  };
  auto parse_string = [&]() -> std::string {
    std::string s;
    if (i >= text.size() || text[i] != '"') {
      return s;
    }
    ++i;
    while (i < text.size()) {
      char c = text[i++];
      if (c == '"') {
        break;
      }
      if (c == '\\' && i < text.size()) {
        char e = text[i++];
        if (e == 'n') {
          s.push_back('\n');
        } else if (e == 'r') {
          s.push_back('\r');
        } else if (e == 't') {
          s.push_back('\t');
        } else {
          s.push_back(e);
        }
      } else {
        s.push_back(c);
      }
    }
    return s;
  };

  skip_ws();
  if (i >= text.size() || text[i] != '{') {
    return result;
  }
  ++i;
  while (true) {
    skip_ws();
    if (i < text.size() && text[i] == '}') {
      break;
    }
    std::string key = parse_string();
    skip_ws();
    if (i < text.size() && text[i] == ':') {
      ++i;
    }
    skip_ws();
    std::string value = parse_string();
    result[key] = value;
    skip_ws();
    if (i < text.size() && text[i] == ',') {
      ++i;
      continue;
    }
    if (i < text.size() && text[i] == '}') {
      break;
    }
  }
  return result;
}

std::string GetString(const std::map<std::string, std::string>& obj,
                      const std::string& key,
                      const std::string& default_value) {
  auto it = obj.find(key);
  return it == obj.end() ? default_value : it->second;
}

}  // namespace ascensionlogs::json
