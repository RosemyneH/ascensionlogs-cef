#include "client_handler.h"

#include "bridge/native_bridge.h"

#include "include/cef_parser.h"
#include "include/wrapper/cef_helpers.h"

#include <fstream>
#include <sstream>
#include <vector>

namespace {

std::string ReadBridgeScript() {
  std::vector<std::string> candidates = {
      ASCENSIONLOGS_RESOURCE_DIR "/ascension_logs_bridge.js",
      "resources/ascension_logs_bridge.js",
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

ClientHandler::ClientHandler() {
  CefMessageRouterConfig config;
  config.js_query_function = "ascensionLogsQuery";
  config.js_cancel_function = "ascensionLogsQueryCancel";
  message_router_ = CefMessageRouterBrowserSide::Create(config);
  message_router_->AddHandler(new ascensionlogs::NativeBridgeHandler(), false);
}

void ClientHandler::OnAfterCreated(CefRefPtr<CefBrowser> browser) {
  CEF_REQUIRE_UI_THREAD();
  browser_ = browser;
}

bool ClientHandler::DoClose(CefRefPtr<CefBrowser> browser) {
  CEF_REQUIRE_UI_THREAD();
  if (is_closing_) {
    return false;
  }
  is_closing_ = true;
  return false;
}

void ClientHandler::OnBeforeClose(CefRefPtr<CefBrowser> browser) {
  CEF_REQUIRE_UI_THREAD();
  is_closing_ = true;
  browser_ = nullptr;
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
  if (url.find("ascensionlogs.gg") != std::string::npos ||
      url.find("localhost") != std::string::npos) {
    InjectBridgeScript(frame);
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
  const std::string script = ReadBridgeScript();
  if (script.empty()) {
    return;
  }
  frame->ExecuteJavaScript(script, frame->GetURL(), 0);
}
