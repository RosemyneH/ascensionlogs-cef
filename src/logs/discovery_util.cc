#include "logs/discovery_util.h"

#include "config/settings_store.h"

namespace ascensionlogs {

void PersistDiscovery(const InstallInfo& info) {
  if (!info.validated && !info.found) {
    return;
  }
  auto& settings = GlobalSettings();
  if (!info.game_root.empty() && (info.validated || info.found)) {
    settings.Mutable().game_root = info.game_root;
  }
  if (!info.logs_dir.empty()) {
    settings.Mutable().logs_dir = info.logs_dir;
  }
  settings.Save();
}

InstallInfo DiscoverAndPersist(const std::filesystem::path& game_root,
                               const std::filesystem::path& logs_dir) {
  GamePathDiscovery discovery(game_root, logs_dir);
  InstallInfo info = discovery.Discover();
  PersistDiscovery(info);
  return info;
}

}  // namespace ascensionlogs
