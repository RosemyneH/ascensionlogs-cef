#include "app.h"

#include "client_handler.h"
#include "config/settings_store.h"
#include "logs/discovery_util.h"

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

constexpr char kHomeUrl[] = "https://ascensionlogs.gg/";
constexpr char kDiskCacheBytes[] = "33554432";   // 32 MiB
constexpr char kMediaCacheBytes[] = "16777216";  // 16 MiB

void ConfigureMemoryFootprint(CefRefPtr<CefCommandLine> command_line) {
  command_line->AppendSwitchWithValue("disk-cache-size", kDiskCacheBytes);
  command_line->AppendSwitchWithValue("media-cache-size", kMediaCacheBytes);

  command_line->AppendSwitch("disable-background-networking");
  command_line->AppendSwitch("disable-component-update");
  command_line->AppendSwitch("disable-domain-reliability");
  command_line->AppendSwitch("disable-sync");
  command_line->AppendSwitch("disable-webrtc");
  command_line->AppendSwitch("disable-gpu-shader-disk-cache");
  command_line->AppendSwitch("enable-low-end-device-mode");
  command_line->AppendSwitch("process-per-site");
  command_line->AppendSwitchWithValue("renderer-process-limit", "1");
  command_line->AppendSwitchWithValue("num-raster-threads", "2");
  command_line->AppendSwitchWithValue("js-flags", "--max-old-space-size=192");
  command_line->AppendSwitchWithValue("enable-features", "NetworkServiceInProcess");
  command_line->AppendSwitchWithValue(
      "disable-features",
      "TranslateUI,IsolateOrigins,site-per-process,BackForwardCache,"
      "InterestFeedContentSuggestions,OptimizationHints,MediaRouter,"
      "SpareRendererForSitePerProcess,AudioServiceOutOfProcess");
}

void ConfigureNetworkAndCerts(CefRefPtr<CefCommandLine> command_line) {
  command_line->AppendSwitch("use-alloy-style");
  ConfigureMemoryFootprint(command_line);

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

class MainBrowserViewDelegate : public CefBrowserViewDelegate {
 public:
  bool OnPopupBrowserViewCreated(CefRefPtr<CefBrowserView> browser_view,
                                 CefRefPtr<CefBrowserView> popup_browser_view,
                                 bool is_devtools) override {
    if (is_devtools) {
      return false;
    }
    CefRefPtr<CefBrowser> opener = browser_view->GetBrowser();
    CefRefPtr<CefBrowser> popup = popup_browser_view->GetBrowser();
    if (opener && popup) {
      popup->GetHost()->CloseBrowser(true);
    }
    return true;
  }

  cef_runtime_style_t GetBrowserRuntimeStyle() override {
    return CEF_RUNTIME_STYLE_ALLOY;
  }

  IMPLEMENT_REFCOUNTING(MainBrowserViewDelegate);
};

class WindowDelegate : public CefWindowDelegate {
 public:
  explicit WindowDelegate(CefRefPtr<CefBrowserView> browser_view)
      : browser_view_(browser_view) {}

  void OnWindowCreated(CefRefPtr<CefWindow> window) override {
    window->AddChildView(browser_view_);
    window->CenterWindow(CefSize(1280, 800));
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

  cef_runtime_style_t GetWindowRuntimeStyle() override {
    return CEF_RUNTIME_STYLE_ALLOY;
  }

 private:
  CefRefPtr<CefBrowserView> browser_view_;
  IMPLEMENT_REFCOUNTING(WindowDelegate);
};

}  // namespace

AscensionLogsApp::AscensionLogsApp() = default;

CefRefPtr<CefClient> AscensionLogsApp::GetDefaultClient() {
  return ClientHandler::GetInstance();
}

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

  static bool window_created = false;
  if (window_created) {
    return;
  }
  window_created = true;

  auto& settings = ascensionlogs::GlobalSettings();
  settings.Load();

  ascensionlogs::DiscoverAndPersist(settings.Get().game_root, settings.Get().logs_dir);

  CefRefPtr<ClientHandler> handler(new ClientHandler());

  CefBrowserSettings browser_settings;

  CefRefPtr<CefBrowserView> browser_view = CefBrowserView::CreateBrowserView(
      handler, kHomeUrl, browser_settings, nullptr, nullptr,
      new MainBrowserViewDelegate());

  CefWindow::CreateTopLevelWindow(new WindowDelegate(browser_view));
}
