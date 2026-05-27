#pragma once

#include <filesystem>
#include <string>

namespace ascensionlogs {

struct Settings {
  std::filesystem::path game_root;
  std::filesystem::path logs_dir;
  std::string upload_url = "https://ascensionlogs.gg/api/upload";
  std::string upload_field = "combatLogs";
};

class SettingsStore {
 public:
  SettingsStore();

  const Settings& Get() const { return settings_; }
  Settings& Mutable() { return settings_; }

  void Load();
  void Save();

 private:
  Settings settings_;
};

SettingsStore& GlobalSettings();

}  // namespace ascensionlogs
