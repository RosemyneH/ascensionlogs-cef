#include "util/paths.h"

#include <cstdlib>
#include <fstream>
#include <system_error>

#if defined(_WIN32)
#include <shlobj.h>
#include <windows.h>
#else
#include <pwd.h>
#include <unistd.h>
#endif

namespace ascensionlogs::paths {

namespace fs = std::filesystem;

fs::path ConfigDir() {
#if defined(_WIN32)
  wchar_t buf[MAX_PATH];
  if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, buf))) {
    return fs::path(buf) / "AscensionLogs";
  }
  return fs::path(std::getenv("APPDATA") ? std::getenv("APPDATA") : ".") /
         "AscensionLogs";
#else
  const char* xdg = std::getenv("XDG_CONFIG_HOME");
  if (xdg && *xdg) {
    return fs::path(xdg) / "ascensionlogs";
  }
  return fs::path(HomeDir()) / ".config" / "ascensionlogs";
#endif
}

fs::path CacheDir() {
#if defined(_WIN32)
  wchar_t buf[MAX_PATH];
  if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf))) {
    return fs::path(buf) / "AscensionLogs" / "cache";
  }
  return ConfigDir() / "cache";
#else
  const char* xdg = std::getenv("XDG_CACHE_HOME");
  if (xdg && *xdg) {
    return fs::path(xdg) / "ascensionlogs";
  }
  return fs::path(HomeDir()) / ".cache" / "ascensionlogs";
#endif
}

fs::path CefUserDataPath() {
#if defined(_WIN32)
  wchar_t buf[MAX_PATH];
  if (SUCCEEDED(SHGetFolderPathW(nullptr, CSIDL_APPDATA, nullptr, 0, buf))) {
    return fs::path(buf) / "ascensionlogs-cef";
  }
  return fs::path(std::getenv("APPDATA") ? std::getenv("APPDATA") : ".") /
         "ascensionlogs-cef";
#else
  const char* xdg = std::getenv("XDG_CONFIG_HOME");
  if (xdg && *xdg) {
    return fs::path(xdg) / "ascensionlogs-cef";
  }
  return fs::path(HomeDir()) / ".config" / "ascensionlogs-cef";
#endif
}

fs::path CefRootCachePath() { return CefUserDataPath(); }

fs::path CefBrowserCachePath() { return CefUserDataPath() / "cache"; }

fs::path SettingsPath() { return ConfigDir() / "settings.json"; }

fs::path PrepareCacheDir() { return CacheDir() / "prepare"; }

std::string HomeDir() {
#if defined(_WIN32)
  const char* userprofile = std::getenv("USERPROFILE");
  return userprofile ? userprofile : "C:\\";
#else
  const char* home = std::getenv("HOME");
  if (home) {
    return home;
  }
  passwd* pw = getpwuid(getuid());
  return pw ? pw->pw_dir : "/";
#endif
}

std::string ReadSymlinkTarget(const fs::path& link) {
  std::error_code ec;
  if (!fs::exists(link, ec)) {
    return {};
  }
  if (fs::is_symlink(link)) {
    auto target = fs::read_symlink(link, ec);
    if (!ec) {
      return target.string();
    }
  }
  return link.string();
}

}  // namespace ascensionlogs::paths
