#include "config/settings_store.h"

#include "util/json_util.h"
#include "util/paths.h"

#include <fstream>
#include <system_error>

namespace ascensionlogs {

namespace fs = std::filesystem;

SettingsStore& GlobalSettings() {
  static SettingsStore store;
  return store;
}

SettingsStore::SettingsStore() { Load(); }

void SettingsStore::Load() {
  const auto path = paths::SettingsPath();
  std::error_code ec;
  fs::create_directories(path.parent_path(), ec);

  std::ifstream in(path);
  if (!in) {
    return;
  }
  std::string content((std::istreambuf_iterator<char>(in)),
                      std::istreambuf_iterator<char>());
  auto obj = json::ParseObject(content);
  const auto game = json::GetString(obj, "gameRoot");
  const auto logs = json::GetString(obj, "logsDir");
  const auto upload = json::GetString(obj, "uploadUrl");
  const auto field = json::GetString(obj, "uploadField");
  if (!game.empty()) {
    settings_.game_root = game;
  }
  if (!logs.empty()) {
    settings_.logs_dir = logs;
  }
  if (!upload.empty()) {
    settings_.upload_url = upload;
  }
  if (!field.empty() && field != "file") {
    settings_.upload_field = field;
  }
}

void SettingsStore::Save() {
  const auto path = paths::SettingsPath();
  std::error_code ec;
  fs::create_directories(path.parent_path(), ec);

  std::map<std::string, std::string> obj;
  if (!settings_.game_root.empty()) {
    obj["gameRoot"] = settings_.game_root.string();
  }
  if (!settings_.logs_dir.empty()) {
    obj["logsDir"] = settings_.logs_dir.string();
  }
  obj["uploadUrl"] = settings_.upload_url;
  obj["uploadField"] = settings_.upload_field;

  std::ofstream out(path);
  out << json::Stringify(obj);
}

}  // namespace ascensionlogs
