#include "logs/log_prepare.h"

#include "logs/zip_writer.h"
#include "util/json_util.h"
#include "util/paths.h"

#include <chrono>
#include <iomanip>
#include <sstream>
#include <system_error>

namespace ascensionlogs {

namespace fs = std::filesystem;

static std::string BundleModeName(BundleMode mode) {
  switch (mode) {
    case BundleMode::kSingle:
      return "single";
    case BundleMode::kDay:
      return "day";
    case BundleMode::kCustom:
      return "custom";
  }
  return "single";
}

static std::string MakePrepareId() {
  const auto now = std::chrono::system_clock::now();
  const auto t = std::chrono::system_clock::to_time_t(now);
  std::tm tm{};
#if defined(_WIN32)
  localtime_s(&tm, &t);
#else
  localtime_r(&t, &tm);
#endif
  std::ostringstream out;
  out << std::put_time(&tm, "%Y%m%d_%H%M%S");
  return out.str();
}

PrepareResult LogPrepareService::Prepare(const PrepareRequest& request) {
  PrepareResult result;
  result.bundle_mode = BundleModeName(request.bundle_mode);

  if (request.paths.empty()) {
    result.error = "No log files selected";
    return result;
  }

  std::vector<fs::path> sources;
  for (const auto& path : request.paths) {
    std::error_code ec;
    if (!fs::is_regular_file(path, ec)) {
      result.error = "Missing log file: " + path.string();
      return result;
    }
    sources.push_back(path);
  }

  const auto staging = paths::PrepareCacheDir() / MakePrepareId();
  std::error_code ec;
  fs::create_directories(staging, ec);
  std::string zip_name = "combat-logs-" + MakePrepareId() + ".zip";
  if (sources.size() == 1) {
    zip_name = sources.front().stem().string() + ".zip";
  }
  const auto zip_path = staging / zip_name;

  std::vector<ZipEntry> entries;
  entries.reserve(sources.size());
  for (const auto& src : sources) {
    ZipEntry entry;
    entry.source = src;
    entry.archive_name = src.filename().string();
    entries.push_back(entry);
  }

  std::ostringstream meta;
  meta << "{\"bundleMode\":\"" << result.bundle_mode << "\",\"clientVersion\":\""
       << APP_VERSION << "\",\"files\":[";
  for (size_t i = 0; i < sources.size(); ++i) {
    if (i > 0) {
      meta << ',';
    }
    meta << json::Escape(sources[i].string());
  }
  meta << "]}";

  if (!ZipWriter::Create(zip_path, entries, meta.str())) {
    result.error = "Failed to create zip archive";
    return result;
  }

  result.ok = true;
  result.zip_path = zip_path;
  result.bytes = fs::file_size(zip_path, ec);
  result.sources = std::move(sources);
  return result;
}

}  // namespace ascensionlogs
