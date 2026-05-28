#pragma once

#include "include/cef_client.h"
#include "include/wrapper/cef_message_router.h"

#include "ui/chrome_header.h"

class ClientHandler : public CefClient,
                      public CefDisplayHandler,
                      public CefLifeSpanHandler,
                      public CefLoadHandler,
                      public CefRequestHandler {
 public:
  ClientHandler();

  static ClientHandler* GetInstance();

  CefRefPtr<CefDisplayHandler> GetDisplayHandler() override { return this; }
  CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override { return this; }
  CefRefPtr<CefLoadHandler> GetLoadHandler() override { return this; }
  CefRefPtr<CefRequestHandler> GetRequestHandler() override { return this; }

  void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
  bool DoClose(CefRefPtr<CefBrowser> browser) override;
  void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;

  bool OnBeforePopup(CefRefPtr<CefBrowser> browser,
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
                     bool* no_javascript_access) override;

  void OnLoadEnd(CefRefPtr<CefBrowser> browser,
                 CefRefPtr<CefFrame> frame,
                 int httpStatusCode) override;

  void OnAddressChange(CefRefPtr<CefBrowser> browser,
                       CefRefPtr<CefFrame> frame,
                       const CefString& url) override;

  bool OnProcessMessageReceived(CefRefPtr<CefBrowser> browser,
                                CefRefPtr<CefFrame> frame,
                                CefProcessId source_process,
                                CefRefPtr<CefProcessMessage> message) override;

  void SetChromeHeader(CefRefPtr<ChromeHeader> header);

  CefRefPtr<CefBrowser> GetBrowser() const { return browser_; }
  CefRefPtr<CefMessageRouterBrowserSide> GetMessageRouter() {
    return message_router_;
  }

 private:
  void InjectAscensionScripts(CefRefPtr<CefFrame> frame);
  void InjectBridgeScript(CefRefPtr<CefFrame> frame);
  void InjectUploadPicker(CefRefPtr<CefFrame> frame);
  void ShowMainWindow(CefRefPtr<CefBrowser> browser);
  void NavigateHomeIfNeeded(CefRefPtr<CefBrowser> browser);
  static bool IsAscensionSiteUrl(const std::string& url);

  CefRefPtr<CefBrowser> browser_;
  CefRefPtr<CefMessageRouterBrowserSide> message_router_;
  CefRefPtr<ChromeHeader> chrome_header_;

  bool is_closing_ = false;
  bool window_shown_ = false;
  bool navigated_home_ = false;

  IMPLEMENT_REFCOUNTING(ClientHandler);
};
