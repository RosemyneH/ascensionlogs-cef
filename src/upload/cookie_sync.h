#pragma once

#include <string>

namespace ascensionlogs {

class CookieSync {
 public:
  static std::string CookieHeaderForUrl(const std::string& url);
};

}  // namespace ascensionlogs
