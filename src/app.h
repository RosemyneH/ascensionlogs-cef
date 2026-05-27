#pragma once

#include "include/cef_app.h"

class AscensionLogsApp : public CefApp, public CefBrowserProcessHandler {
 public:
  AscensionLogsApp();

  CefRefPtr<CefBrowserProcessHandler> GetBrowserProcessHandler() override {
    return this;
  }

  void OnBeforeCommandLineProcessing(
      const CefString& process_type,
      CefRefPtr<CefCommandLine> command_line) override;

  void OnContextInitialized() override;

 private:
  IMPLEMENT_REFCOUNTING(AscensionLogsApp);
};
