#pragma once

#include "include/cef_browser.h"
#include "include/views/cef_button_delegate.h"
#include "include/views/cef_panel.h"
#include "include/views/cef_panel_delegate.h"
#include "include/views/cef_view.h"
#include "include/views/cef_textfield.h"
#include "include/views/cef_textfield_delegate.h"

class ChromeHeader : public CefPanelDelegate,
                     public CefButtonDelegate,
                     public CefTextfieldDelegate {
 public:
  enum ControlId {
    ID_HEADER_PANEL = 100,
    ID_SEARCH_FIELD = 101,
    ID_UPLOAD = 102,
    ID_RANKINGS = 103,
    ID_STATISTICS = 104,
    ID_ARMORY = 105,
  };

  ChromeHeader();

  CefRefPtr<CefPanel> CreatePanel();
  void AttachBrowser(CefRefPtr<CefBrowser> browser);

  CefSize GetPreferredSize(CefRefPtr<CefView> view) override;

  void OnButtonPressed(CefRefPtr<CefButton> button) override;
  bool OnKeyEvent(CefRefPtr<CefTextfield> textfield,
                   const CefKeyEvent& event) override;

 private:
  void Navigate(const std::string& url);
  void NavigateSearch();

  CefRefPtr<CefBrowser> browser_;
  CefRefPtr<CefPanel> panel_;
  CefRefPtr<CefTextfield> search_field_;

  IMPLEMENT_REFCOUNTING(ChromeHeader);
};
