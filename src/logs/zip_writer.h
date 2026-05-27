#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace ascensionlogs {

struct ZipEntry {
  std::filesystem::path source;
  std::string archive_name;
};

class ZipWriter {
 public:
  static bool Create(const std::filesystem::path& zip_path,
                     const std::vector<ZipEntry>& entries,
                     const std::string& metadata_json);
};

}  // namespace ascensionlogs
