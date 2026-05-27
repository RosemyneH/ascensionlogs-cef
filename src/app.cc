#include "app.h"

#include "client_handler.h"
#include "config/settings_store.h"
#include "logs/game_path_discovery.h"

#include "include/cef_browser.h"
#include "include/cef_command_line.h"
#include "include/views/cef_browser_view.h"
#include "include/views/cef_window.h"
#include "include/wrapper/cef_helpers.h"

#include <filesystem>

namespace {

#if defined(__linux__)
const char kSslCertDir[] = "/etc/ssl/certs";
#endif

void ConfigureNetworkAndCerts(CefRefPtr<CefCommandLine> command_line) {
#if defined(__linux__)
  if (std::filesystem::is_directory(kSslCertDir)) {
    command_line->AppendSwitchWithValue("ssl-cert-dir", kSslCertDir);
  }
  command_line->AppendSwitch("use-system-default-certificates");
#endif
  command_line->AppendSwitchWithValue(
      "user-agent",
      "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) "
      "Chrome/131.0.0.0 Safari/537.36 AscensionLogsCEF/" APP_VERSION);
}

}  // namespace

namespace {

const char kHomeUrl[] = "https://ascensionlogs.gg/";

class WindowDelegate : public CefWindowDelegate {
 public:
  explicit WindowDelegate(CefRefPtr<CefBrowserView> browser_view)
      : browser_view_(browser_view) {}

  void OnWindowCreated(CefRefPtr<CefWindow> window) override {
    window->AddChildView(browser_view_);
    window->Show();
  }

  void OnWindowDestroyed(CefRefPtr<CefWindow> window) override {
    (void)window;
    browser_view_ = nullptr;
  }

  bool CanClose(CefRefPtr<CefWindow> window) override {
    (void)window;
    CefRefPtr<CefBrowser> browser = browser_view_->GetBrowser();
    if (browser) {
      return browser->GetHost()->TryCloseBrowser();
    }
    return true;
  }

  CefSize GetPreferredSize(CefRefPtr<CefView> view) override {
    (void)view;
    return CefSize(1280, 800);
  }

 private:
  CefRefPtr<CefBrowserView> browser_view_;
  IMPLEMENT_REFCOUNTING(WindowDelegate);
};

}  // namespace

AscensionLogsApp::AscensionLogsApp() = default;

void AscensionLogsApp::OnBeforeCommandLineProcessing(
    const CefString& process_type,
    CefRefPtr<CefCommandLine> command_line) {
  (void)process_type;
  ConfigureNetworkAndCerts(command_line);
}

void AscensionLogsApp::OnWebKitInitialized() {
  CefMessageRouterConfig config;
  config.js_query_function = "ascensionLogsQuery";
  config.js_cancel_function = "ascensionLogsQueryCancel";
  render_router_ = CefMessageRouterRendererSide::Create(config);
}

void AscensionLogsApp::OnContextCreated(CefRefPtr<CefBrowser> browser,
                                        CefRefPtr<CefFrame> frame,
                                        CefRefPtr<CefV8Context> context) {
  if (render_router_) {
    render_router_->OnContextCreated(browser, frame, context);
  }
}

void AscensionLogsApp::OnContextReleased(CefRefPtr<CefBrowser> browser,
                                         CefRefPtr<CefFrame> frame,
                                         CefRefPtr<CefV8Context> context) {
  if (render_router_) {
    render_router_->OnContextReleased(browser, frame, context);
  }
}

bool AscensionLogsApp::OnProcessMessageReceived(
    CefRefPtr<CefBrowser> browser,
    CefRefPtr<CefFrame> frame,
    CefProcessId source_process,
    CefRefPtr<CefProcessMessage> message) {
  if (render_router_) {
    return render_router_->OnProcessMessageReceived(browser, frame, source_process,
                                                   message);
  }
  return false;
}

void AscensionLogsApp::OnContextInitialized() {
  CEF_REQUIRE_UI_THREAD();

  auto& settings = ascensionlogs::GlobalSettings();
  settings.Load();

  ascensionlogs::GamePathDiscovery discovery(settings.Get().game_root,
                                             settings.Get().logs_dir);
  const auto info = discovery.Discover();
  if (info.found) {
    if (settings.Mutable().game_root.empty()) {
      settings.Mutable().game_root = info.game_root;
    }
    if (settings.Mutable().logs_dir.empty()) {
      settings.Mutable().logs_dir = info.logs_dir;
    }
    settings.Save();
  }

  CefBrowserSettings browser_settings;
  CefRefPtr<ClientHandler> handler(new ClientHandler());
  CefRefPtr<CefBrowserView> browser_view = CefBrowserView::CreateBrowserView(
      handler, kHomeUrl, browser_settings, nullptr, nullptr, nullptr);
  CefWindow::CreateTopLevelWindow(new WindowDelegate(browser_view));
}
