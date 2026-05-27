#include "logs/zip_writer.h"

#define MINIZ_NO_STDIO
#include "miniz.h"

#include <fstream>
#include <vector>

namespace ascensionlogs {

namespace fs = std::filesystem;

static bool ReadFileBytes(const fs::path& path, std::vector<unsigned char>& out) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    return false;
  }
  in.seekg(0, std::ios::end);
  const auto size = in.tellg();
  in.seekg(0, std::ios::beg);
  out.resize(static_cast<size_t>(size));
  in.read(reinterpret_cast<char*>(out.data()), size);
  return in.good() || in.eof();
}

bool ZipWriter::Create(const fs::path& zip_path,
                       const std::vector<ZipEntry>& entries,
                       const std::string& metadata_json) {
  mz_zip_archive zip{};
  if (!mz_zip_writer_init_heap(&zip, 0, 1024 * 1024)) {
    return false;
  }

  auto add_buffer = [&](const std::string& name, const std::vector<unsigned char>& data) {
    return mz_zip_writer_add_mem(&zip, name.c_str(), data.data(), data.size(),
                               MZ_BEST_COMPRESSION);
  };

  for (const auto& entry : entries) {
    std::vector<unsigned char> bytes;
    if (!ReadFileBytes(entry.source, bytes)) {
      mz_zip_writer_end(&zip);
      return false;
    }
    const std::string name = entry.archive_name.empty()
                                 ? entry.source.filename().string()
                                 : entry.archive_name;
    if (!add_buffer(name, bytes)) {
      mz_zip_writer_end(&zip);
      return false;
    }
  }

  if (!metadata_json.empty()) {
    std::vector<unsigned char> meta(metadata_json.begin(), metadata_json.end());
    if (!add_buffer("metadata.json", meta)) {
      mz_zip_writer_end(&zip);
      return false;
    }
  }

  void* heap = nullptr;
  size_t size = 0;
  if (!mz_zip_writer_finalize_heap_archive(&zip, &heap, &size)) {
    mz_zip_writer_end(&zip);
    return false;
  }
  mz_zip_writer_end(&zip);

  std::ofstream out(zip_path, std::ios::binary);
  out.write(static_cast<const char*>(heap), static_cast<std::streamsize>(size));
  mz_free(heap);
  return static_cast<bool>(out);
}

}  // namespace ascensionlogs
