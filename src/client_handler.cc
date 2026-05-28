#include "client_handler.h"

#include "bridge/native_bridge.h"

#include "include/cef_app.h"

#include "include/base/cef_logging.h"
#include "include/views/cef_browser_view.h"
#include "include/views/cef_window.h"
#include "include/wrapper/cef_helpers.h"

#include <fstream>
#include <sstream>
#include <vector>

namespace {

ClientHandler* g_instance = nullptr;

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

}  // namespace

bool ClientHandler::IsAscensionSiteUrl(const std::string& url) {
  return url.find("ascensionlogs.gg") != std::string::npos ||
         url.find("localhost") != std::string::npos;
}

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

void ClientHandler::SetChromeHeader(CefRefPtr<ChromeHeader> header) {
  chrome_header_ = header;
}

namespace {
constexpr char kHomeUrl[] = "https://ascensionlogs.gg/";
}  // namespace

void ClientHandler::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
  CEF_REQUIRE_UI_THREAD();
  browser_ = browser;
  if (chrome_header_) {
    chrome_header_->AttachBrowser(browser);
  }
  NavigateHomeIfNeeded(browser);
  ShowMainWindow(browser);
}

void ClientHandler::NavigateHomeIfNeeded(CefRefPtr<CefBrowser> browser) {
  if (navigated_home_) {
    return;
  }
  navigated_home_ = true;
  browser->GetMainFrame()->LoadURL(kHomeUrl);
}

bool ClientHandler::DoClose(CefRefPtr<CefBrowser> browser) {
  CEF_REQUIRE_UI_THREAD();
  (void)browser;
  if (!is_closing_) {
    is_closing_ = true;
  }
  return false;
}

void ClientHandler::OnBeforeClose(CefRefPtr<CefBrowser> browser) {
  CEF_REQUIRE_UI_THREAD();
  (void)browser;
  is_closing_ = true;
  browser_ = nullptr;
  CefQuitMessageLoop();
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

void ClientHandler::ShowMainWindow(CefRefPtr<CefBrowser> browser) {
  if (auto browser_view = CefBrowserView::GetForBrowser(browser)) {
    if (auto window = browser_view->GetWindow()) {
      window->Show();
      window->Activate();
      window_shown_ = true;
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
  ShowMainWindow(browser);

  if (IsAscensionSiteUrl(url)) {
    InjectAscensionScripts(frame);
  }
}

void ClientHandler::OnAddressChange(CefRefPtr<CefBrowser> browser,
                                    CefRefPtr<CefFrame> frame,
                                    const CefString& url) {
  CEF_REQUIRE_UI_THREAD();
  (void)browser;
  if (!frame->IsMain()) {
    return;
  }
  if (IsAscensionSiteUrl(url.ToString())) {
    InjectAscensionScripts(frame);
  }
}

void ClientHandler::InjectAscensionScripts(CefRefPtr<CefFrame> frame) {
  InjectBridgeScript(frame);
  InjectUploadPicker(frame);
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
