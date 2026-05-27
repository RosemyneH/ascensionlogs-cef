#include "bridge/native_bridge.h"

#include "config/settings_store.h"
#include "logs/discovery_util.h"
#include "logs/game_path_discovery.h"
#include "logs/log_grouper.h"
#include "logs/log_prepare.h"
#include "upload/upload_client.h"
#include "util/json_util.h"

#include <filesystem>
#include <sstream>

namespace ascensionlogs {

namespace {

std::string ExtractStringField(const std::string& json, const std::string& key) {
  const std::string needle = "\"" + key + "\":";
  const auto pos = json.find(needle);
  if (pos == std::string::npos) {
    return {};
  }
  size_t i = pos + needle.size();
  while (i < json.size() && (json[i] == ' ' || json[i] == '"')) {
    if (json[i] == '"') {
      ++i;
      break;
    }
    ++i;
  }
  std::string value;
  while (i < json.size() && json[i] != '"' && json[i] != ',') {
    value.push_back(json[i++]);
  }
  return value;
}

bool ExtractBoolField(const std::string& json, const std::string& key) {
  const std::string needle = "\"" + key + "\":";
  const auto pos = json.find(needle);
  if (pos == std::string::npos) {
    return false;
  }
  return json.find("true", pos) != std::string::npos &&
         json.find("true", pos) < json.find('}', pos);
}

std::vector<std::filesystem::path> ExtractPathsArray(const std::string& json) {
  std::vector<std::filesystem::path> paths;
  const auto pos = json.find("\"paths\"");
  if (pos == std::string::npos) {
    return paths;
  }
  size_t i = json.find('[', pos);
  if (i == std::string::npos) {
    return paths;
  }
  ++i;
  while (i < json.size()) {
    const auto start = json.find('"', i);
    if (start == std::string::npos) {
      break;
    }
    const auto end = json.find('"', start + 1);
    if (end == std::string::npos) {
      break;
    }
    paths.emplace_back(json.substr(start + 1, end - start - 1));
    i = end + 1;
    if (json.find(']', i) != std::string::npos &&
        json.find(',', i) > json.find(']', i)) {
      break;
    }
  }
  return paths;
}

}  // namespace

bool NativeBridgeHandler::OnQuery(CefRefPtr<CefBrowser> browser,
                                  CefRefPtr<CefFrame> frame,
                                  int64_t query_id,
                                  const CefString& request,
                                  bool persistent,
                                  CefRefPtr<Callback> callback) {
  (void)browser;
  (void)frame;
  (void)query_id;
  (void)persistent;
  const std::string response = HandleRequest(request.ToString());
  callback->Success(response);
  return true;
}

void NativeBridgeHandler::OnQueryCanceled(CefRefPtr<CefBrowser> browser,
                                          CefRefPtr<CefFrame> frame,
                                          int64_t query_id) {
  (void)browser;
  (void)frame;
  (void)query_id;
}

std::string NativeBridgeHandler::HandleRequest(const std::string& request) {
  const auto colon = request.find(':');
  const std::string method = colon == std::string::npos ? request : request.substr(0, colon);
  const std::string payload = colon == std::string::npos ? "{}" : request.substr(colon + 1);

  auto& settings = GlobalSettings();

  auto formatInstallInfo = [](const InstallInfo& info) {
    std::ostringstream out;
    out << "{\"ok\":true"
        << ",\"found\":" << (info.found ? "true" : "false")
        << ",\"validated\":" << (info.validated ? "true" : "false")
        << ",\"needsSetup\":" << (info.needs_setup ? "true" : "false")
        << ",\"gameRoot\":" << json::Escape(info.game_root.string())
        << ",\"logsDir\":" << json::Escape(info.logs_dir.string())
        << ",\"combatLogsDir\":" << json::Escape(info.combat_logs_dir.string())
        << ",\"latestLog\":" << json::Escape(info.latest_log.string())
        << ",\"message\":" << json::Escape(info.message) << "}";
    return out.str();
  };

  if (method == "getInstallInfo") {
    const auto info =
        DiscoverAndPersist(settings.Get().game_root, settings.Get().logs_dir);
    return formatInstallInfo(info);
  }

  if (method == "setGameRoot") {
    const std::string path = ExtractStringField(payload, "gameRoot");
    if (path.empty()) {
      return "{\"ok\":false,\"error\":\"gameRoot required\"}";
    }
    const auto info = DiscoverAndPersist(path, {});
    if (!info.validated && !info.found) {
      return "{\"ok\":false,\"error\":" + json::Escape(info.message.empty()
                                                             ? "No game install found"
                                                             : info.message) +
             "}";
    }
    std::ostringstream out;
    out << "{\"ok\":true";
    out << ",\"needsSetup\":" << (info.needs_setup ? "true" : "false");
    out << ",\"validated\":" << (info.validated ? "true" : "false") << "}";
    return out.str();
  }

  if (method == "listLogs") {
    const auto info =
        DiscoverAndPersist(settings.Get().game_root, settings.Get().logs_dir);
    if (!info.found && !info.validated) {
      return "{\"ok\":false,\"error\":\"No WoWCombatLog .txt files found under ~/Games or Steam\"}";
    }
    const auto groups = LogGrouper::GroupByDay(info.log_files);
    if (groups.empty()) {
      return "{\"ok\":true,\"groups\":[],\"message\":\"No combat log files found yet\"}";
    }
    std::ostringstream out;
    out << "{\"ok\":true,\"groups\":[";
    bool first_group = true;
    for (const auto& group : groups) {
      if (!first_group) {
        out << ',';
      }
      first_group = false;
      out << "{\"day\":" << json::Escape(group.day) << ",\"files\":[";
      for (size_t i = 0; i < group.files.size(); ++i) {
        if (i > 0) {
          out << ',';
        }
        out << "{\"path\":" << json::Escape(group.files[i].path.string())
            << ",\"size\":" << group.files[i].size << '}';
      }
      out << "]}";
    }
    out << "]}";
    return out.str();
  }

  if (method == "prepareLog") {
    PrepareRequest req;
    req.paths = ExtractPathsArray(payload);
    const std::string mode = ExtractStringField(payload, "bundleMode");
    if (mode == "day") {
      req.bundle_mode = BundleMode::kDay;
    } else if (mode == "custom") {
      req.bundle_mode = BundleMode::kCustom;
    } else {
      req.bundle_mode = BundleMode::kSingle;
    }
    if (req.paths.empty()) {
      const auto info =
          DiscoverAndPersist(settings.Get().game_root, settings.Get().logs_dir);
      if (!info.found || info.latest_log.empty()) {
        return "{\"ok\":false,\"error\":\"No combat log found\"}";
      }
      req.paths.push_back(info.latest_log);
    }
    if (ExtractBoolField(payload, "bundleDay") && req.paths.size() == 1) {
      const auto info =
          DiscoverAndPersist(settings.Get().game_root, settings.Get().logs_dir);
      const auto groups = LogGrouper::GroupByDay(info.log_files);
      const std::string day = LogGrouper::DayKey(
          std::filesystem::last_write_time(req.paths.front()));
      req.paths.clear();
      for (const auto& group : groups) {
        if (group.day == day) {
          for (const auto& file : group.files) {
            req.paths.push_back(file.path);
          }
          break;
        }
      }
      req.bundle_mode = BundleMode::kDay;
    }
    const auto result = LogPrepareService().Prepare(req);
    if (!result.ok) {
      return "{\"ok\":false,\"error\":" + json::Escape(result.error) + "}";
    }
    std::ostringstream out;
    out << "{\"ok\":true,\"zipPath\":" << json::Escape(result.zip_path.string())
        << ",\"bytes\":" << result.bytes << ",\"bundleMode\":"
        << json::Escape(result.bundle_mode) << "}";
    return out.str();
  }

  if (method == "uploadPrepared") {
    const std::string zip = ExtractStringField(payload, "zipPath");
    if (zip.empty()) {
      return "{\"ok\":false,\"error\":\"zipPath required\"}";
    }
    UploadOptions options;
    options.url = settings.Get().upload_url;
    options.file_field = settings.Get().upload_field;
    auto addField = [&](const char* key) {
      const auto value = ExtractStringField(payload, key);
      if (!value.empty()) {
        options.fields[key] = value;
      }
    };
    addField("title");
    addField("guild_id");
    addField("visibility");
    addField("timezone");
    const auto result = UploadClient().Upload(zip, options);
    if (!result.ok) {
      return "{\"ok\":false,\"error\":" + json::Escape(result.error) +
             ",\"httpCode\":" + std::to_string(result.http_code) + "}";
    }
    return "{\"ok\":true,\"httpCode\":" + std::to_string(result.http_code) + "}";
  }

  if (method == "openUploadPage") {
    return "{\"ok\":true}";
  }

  return "{\"ok\":false,\"error\":\"Unknown method\"}";
}

}  // namespace ascensionlogs
