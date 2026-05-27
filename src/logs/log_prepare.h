#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace ascensionlogs {

enum class BundleMode { kSingle, kDay, kCustom };

struct PrepareRequest {
  std::vector<std::filesystem::path> paths;
  BundleMode bundle_mode = BundleMode::kSingle;
};

struct PrepareResult {
  bool ok = false;
  std::string error;
  std::filesystem::path zip_path;
  std::uintmax_t bytes = 0;
  std::string bundle_mode;
  std::vector<std::filesystem::path> sources;
};

class LogPrepareService {
 public:
  PrepareResult Prepare(const PrepareRequest& request);
};

}  // namespace ascensionlogs
