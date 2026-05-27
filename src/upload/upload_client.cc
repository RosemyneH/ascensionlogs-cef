#include "upload/upload_client.h"

#include "upload/cookie_sync.h"

#include <curl/curl.h>
#include <fstream>

namespace ascensionlogs {

namespace fs = std::filesystem;

namespace {

size_t WriteCallback(void* contents, size_t size, size_t nmemb, void* userp) {
  const size_t total = size * nmemb;
  auto* out = static_cast<std::string*>(userp);
  out->append(static_cast<char*>(contents), total);
  return total;
}

int ProgressCallback(void* clientp,
                     curl_off_t dltotal,
                     curl_off_t dlnow,
                     curl_off_t ultotal,
                     curl_off_t ulnow) {
  (void)dltotal;
  (void)dlnow;
  auto* fn = static_cast<UploadClient::ProgressFn*>(clientp);
  if (!fn || !*fn || ultotal <= 0) {
    return 0;
  }
  (*fn)(static_cast<double>(ulnow) / static_cast<double>(ultotal));
  return 0;
}

}  // namespace

UploadResult UploadClient::Upload(const fs::path& zip_path,
                                  const UploadOptions& options,
                                  ProgressFn progress) {
  UploadResult result;
  if (!fs::exists(zip_path)) {
    result.error = "Zip file not found";
    return result;
  }

  curl_global_init(CURL_GLOBAL_DEFAULT);
  CURL* curl = curl_easy_init();
  if (!curl) {
    result.error = "Failed to init curl";
    return result;
  }

  curl_mime* mime = curl_mime_init(curl);
  curl_mimepart* part = curl_mime_addpart(mime);
  curl_mime_name(part, options.file_field.c_str());
  curl_mime_filedata(part, zip_path.string().c_str());
  curl_mime_filename(part, zip_path.filename().string().c_str());
  curl_mime_type(part, "application/zip");

  for (const auto& [key, value] : options.fields) {
    curl_mimepart* field = curl_mime_addpart(mime);
    curl_mime_name(field, key.c_str());
    curl_mime_data(field, value.c_str(), CURL_ZERO_TERMINATED);
  }

  struct curl_slist* headers = nullptr;
  const std::string cookie = CookieSync::CookieHeaderForUrl(options.url);
  if (!cookie.empty()) {
    const std::string header = "Cookie: " + cookie;
    headers = curl_slist_append(headers, header.c_str());
  }

  curl_easy_setopt(curl, CURLOPT_URL, options.url.c_str());
  curl_easy_setopt(curl, CURLOPT_MIMEPOST, mime);
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &result.response_body);
  curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(curl, CURLOPT_USERAGENT, "AscensionLogsCEF/" APP_VERSION);
  curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
  if (progress) {
    curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, ProgressCallback);
    curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &progress);
    curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
  }

  const CURLcode code = curl_easy_perform(curl);
  if (code != CURLE_OK) {
    result.error = curl_easy_strerror(code);
  } else {
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &result.http_code);
    result.ok = result.http_code >= 200 && result.http_code < 300;
    if (!result.ok) {
      result.error = "HTTP " + std::to_string(result.http_code);
    }
  }

  curl_slist_free_all(headers);
  curl_mime_free(mime);
  curl_easy_cleanup(curl);
  curl_global_cleanup();
  return result;
}

}  // namespace ascensionlogs
