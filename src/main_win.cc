#include "app.h"
#include "util/paths.h"

#include "include/cef_command_line.h"
#include "include/wrapper/cef_helpers.h"

#if defined(CEF_USE_SANDBOX)
#include "include/cef_sandbox_win.h"
#endif

int APIENTRY wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int) {
  CefMainArgs main_args(instance);

  CefRefPtr<AscensionLogsApp> app(new AscensionLogsApp);
  int exit_code = CefExecuteProcess(main_args, app.get(), nullptr);
  if (exit_code >= 0) {
    return exit_code;
  }

#if defined(CEF_USE_SANDBOX)
  CefScopedSandboxInfo sandbox_info;
  void* sandbox_info_ptr = sandbox_info.sandbox_info();
#else
  void* sandbox_info_ptr = nullptr;
#endif

  CefSettings settings;
  const auto config_dir = ascensionlogs::paths::ConfigDir();
  const auto cache_dir = ascensionlogs::paths::CacheDir();
  CefString(&settings.root_cache_path)
      .FromString((config_dir / "cef_profile").string());
  CefString(&settings.cache_path).FromString((cache_dir / "cef").string());
  settings.persist_session_cookies = true;

#if !defined(CEF_USE_SANDBOX)
  settings.no_sandbox = true;
#endif

  if (!CefInitialize(main_args, settings, app.get(), sandbox_info_ptr)) {
    return CefGetExitCode();
  }

  CefRunMessageLoop();
  CefShutdown();
  return 0;
}
