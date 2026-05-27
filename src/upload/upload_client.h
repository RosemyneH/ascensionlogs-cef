#pragma once

#include <filesystem>
#include <functional>
#include <map>
#include <string>

namespace ascensionlogs {

struct UploadOptions {
  std::string url;
  std::string file_field = "file";
  std::map<std::string, std::string> fields;
};

struct UploadResult {
  bool ok = false;
  long http_code = 0;
  std::string response_body;
  std::string error;
};

class UploadClient {
 public:
  using ProgressFn = std::function<void(double)>;

  UploadResult Upload(const std::filesystem::path& zip_path,
                      const UploadOptions& options,
                      ProgressFn progress = nullptr);
};

}  // namespace ascensionlogs
