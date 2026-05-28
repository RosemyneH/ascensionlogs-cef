#pragma once

#include <filesystem>
#include <string>

namespace ascensionlogs::paths {

std::filesystem::path ConfigDir();
std::filesystem::path CacheDir();
std::filesystem::path CefUserDataPath();
std::filesystem::path CefRootCachePath();
std::filesystem::path CefBrowserCachePath();
std::filesystem::path SettingsPath();
std::filesystem::path PrepareCacheDir();

std::string HomeDir();
std::string ReadSymlinkTarget(const std::filesystem::path& link);

}  // namespace ascensionlogs::paths
