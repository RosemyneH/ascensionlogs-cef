#pragma once

#include "logs/game_path_discovery.h"

#include <filesystem>

namespace ascensionlogs {

void PersistDiscovery(const InstallInfo& info);

InstallInfo DiscoverAndPersist(const std::filesystem::path& game_root = {},
                               const std::filesystem::path& logs_dir = {});

}  // namespace ascensionlogs
