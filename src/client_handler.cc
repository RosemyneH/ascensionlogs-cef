#include "client_handler.h"

#include "bridge/native_bridge.h"

#include "include/base/cef_logging.h"
#include "include/cef_parser.h"
#include "include/views/cef_browser_view.h"
#include "include/views/cef_window.h"
#include "include/wrapper/cef_helpers.h"

#include <fstream>
#include <sstream>
#include <vector>

namespace {

ClientHandler* g_instance = nullptr;

const char kHomeUrl[] = "https://ascensionlogs.gg/";

std::string ReadResourceFile(const char* name) {
  std::vector<std::string> candidates = {
      std::string(ASCENSIONLOGS_RESOURCE_DIR "/") + name,
      std::string("resources/") + name,
  };
  for (const auto& path : candidates) {
    std::ifstream in(path);
    if (in) {
      std::ostringstream ss;
      ss << in.rdbuf();
      return ss.str();
    }
  }
  return {};
}

bool IsUploadPageUrl(const std::string& url) {
  const auto pos = url.find("ascensionlogs.gg");
  if (pos == std::string::npos) {
    return false;
  }
  return url.find("/upload", pos) != std::string::npos;
}

}  // namespace

ClientHandler::ClientHandler() {
  DCHECK(!g_instance);
  g_instance = this;

  CefMessageRouterConfig config;
  config.js_query_function = "ascensionLogsQuery";
  config.js_cancel_function = "ascensionLogsQueryCancel";
  message_router_ = CefMessageRouterBrowserSide::Create(config);
  message_router_->AddHandler(new ascensionlogs::NativeBridgeHandler(), false);
}

ClientHandler* ClientHandler::GetInstance() {
  return g_instance;
}

void ClientHandler::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
  CEF_REQUIRE_UI_THREAD();
  browser_ = browser;
}

bool ClientHandler::DoClose(CefRefPtr<CefBrowser> browser) {
  CEF_REQUIRE_UI_THREAD();
  (void)browser;
  if (is_closing_) {
    return false;
  }
  is_closing_ = true;
  return false;
}

void ClientHandler::OnBeforeClose(CefRefPtr<CefBrowser> browser) {
  CEF_REQUIRE_UI_THREAD();
  (void)browser;
  is_closing_ = true;
  browser_ = nullptr;
}

bool ClientHandler::OnBeforePopup(
    CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    int popup_id,
    const CefString& target_url,
    const CefString& target_frame_name,
    CefLifeSpanHandler::WindowOpenDisposition target_disposition,
    bool user_gesture,
    const CefPopupFeatures& popupFeatures,
    CefWindowInfo& windowInfo,
    CefRefPtr<CefClient>& client,
    CefBrowserSettings& settings,
    CefRefPtr<CefDictionaryValue>& extra_info,
    bool* no_javascript_access) {
  CEF_REQUIRE_UI_THREAD();
  (void)frame;
  (void)popup_id;
  (void)target_frame_name;
  (void)target_disposition;
  (void)user_gesture;
  (void)popupFeatures;
  (void)windowInfo;
  (void)client;
  (void)settings;
  (void)extra_info;
  (void)no_javascript_access;

  if (!target_url.empty()) {
    browser->GetMainFrame()->LoadURL(target_url);
  }
  return true;
}

bool ClientHandler::IsSplashUrl(const std::string& url) const {
  return url.rfind("data:text/html", 0) == 0;
}

void ClientHandler::ShowMainWindow(CefRefPtr<CefBrowser> browser) {
  if (window_shown_) {
    return;
  }
  window_shown_ = true;
  if (auto browser_view = CefBrowserView::GetForBrowser(browser)) {
    if (auto window = browser_view->GetWindow()) {
      window->Show();
    }
  }
}

void ClientHandler::OnLoadEnd(CefRefPtr<CefBrowser> browser,
                               CefRefPtr<CefFrame> frame,
                               int httpStatusCode) {
  CEF_REQUIRE_UI_THREAD();
  (void)httpStatusCode;
  if (!frame->IsMain()) {
    return;
  }

  const std::string url = frame->GetURL();
  if (pending_home_ && IsSplashUrl(url)) {
    pending_home_ = false;
    frame->LoadURL(kHomeUrl);
    ShowMainWindow(browser);
    return;
  }

  ShowMainWindow(browser);

  if (url.find("ascensionlogs.gg") != std::string::npos ||
      url.find("localhost") != std::string::npos) {
    InjectBridgeScript(frame);
    if (IsUploadPageUrl(url)) {
      InjectUploadPicker(frame);
    }
  }
}

bool ClientHandler::OnProcessMessageReceived(
    CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    CefProcessId source_process,
    CefRefPtr<CefProcessMessage> message) {
  return message_router_->OnProcessMessageReceived(browser, frame, source_process,
                                                 message);
}

void ClientHandler::InjectBridgeScript(CefRefPtr<CefFrame> frame) {
  const std::string script = ReadResourceFile("ascension_logs_bridge.js");
  if (script.empty()) {
    return;
  }
  frame->ExecuteJavaScript(script, frame->GetURL(), 0);
}

void ClientHandler::InjectUploadPicker(CefRefPtr<CefFrame> frame) {
  const std::string script = ReadResourceFile("upload_picker.js");
  if (script.empty()) {
    return;
  }
  frame->ExecuteJavaScript(script, frame->GetURL(), 0);
}
