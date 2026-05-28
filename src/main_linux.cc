#include "app.h"
#include "util/paths.h"
#include "util/single_instance.h"

#if defined(CEF_X11)
#include <X11/Xlib.h>
#endif

#include "include/cef_command_line.h"
#include "include/internal/cef_string.h"
#include "include/wrapper/cef_helpers.h"

#include <filesystem>
#include <system_error>

#if defined(CEF_X11)
namespace {

int XErrorHandlerImpl(Display* display, XErrorEvent* event) {
  (void)display;
  (void)event;
  return 0;
}

int XIOErrorHandlerImpl(Display* display) {
  (void)display;
  return 0;
}

}  // namespace
#endif

NO_STACK_PROTECTOR
int main(int argc, char* argv[]) {
  if (!ascensionlogs::SingleInstance::IsCefSubprocess(argc, argv)) {
    ascensionlogs::SingleInstance::PrepareFreshInstance();
    ascensionlogs::SingleInstance::InstallSignalHandlers();
  }

  CefMainArgs main_args(argc, argv);

  CefRefPtr<AscensionLogsApp> app(new AscensionLogsApp);
  int exit_code = CefExecuteProcess(main_args, app.get(), nullptr);
  if (exit_code >= 0) {
    return exit_code;
  }

#if defined(CEF_X11)
  XSetErrorHandler(XErrorHandlerImpl);
  XSetIOErrorHandler(XIOErrorHandlerImpl);
#endif

  const auto user_data = ascensionlogs::paths::CefUserDataPath();
  const auto browser_cache = ascensionlogs::paths::CefBrowserCachePath();
  std::error_code ec;
  std::filesystem::create_directories(user_data, ec);
  std::filesystem::create_directories(browser_cache, ec);

  CefSettings settings;
  CefString(&settings.root_cache_path).FromString(user_data.string());
  CefString(&settings.cache_path).FromString(browser_cache.string());
  settings.persist_session_cookies = true;

#if !defined(CEF_USE_SANDBOX)
  settings.no_sandbox = true;
#endif

  if (!CefInitialize(main_args, settings, app.get(), nullptr)) {
    ascensionlogs::SingleInstance::Shutdown();
    return CefGetExitCode();
  }

  ascensionlogs::SingleInstance::SetBrowserMainPid(getpid());

  CefRunMessageLoop();
  CefShutdown();
  ascensionlogs::SingleInstance::Shutdown();
  return 0;
}
