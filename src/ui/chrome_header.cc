#include "ui/chrome_header.h"

#include "include/cef_parser.h"
#include "include/internal/cef_types.h"
#include "include/views/cef_box_layout.h"
#include "include/views/cef_label_button.h"
#include "include/views/cef_panel.h"
#include "include/views/cef_textfield.h"
#include "include/wrapper/cef_helpers.h"

namespace {

constexpr char kSiteOrigin[] = "https://ascensionlogs.gg";
constexpr cef_color_t kHeaderBackground = 0xFF16161F;
constexpr cef_color_t kHeaderForeground = 0xFFE8E8F0;
constexpr int kHeaderHeight = 44;

CefRefPtr<CefLabelButton> MakeNavButton(ChromeHeader* delegate,
                                        const char* label,
                                        int id) {
  CefRefPtr<CefLabelButton> button =
      CefLabelButton::CreateLabelButton(delegate, label);
  button->SetID(id);
  button->SetFocusable(true);
  return button;
}

}  // namespace

ChromeHeader::ChromeHeader() = default;

CefRefPtr<CefPanel> ChromeHeader::CreatePanel() {
  panel_ = CefPanel::CreatePanel(this);
  panel_->SetID(ID_HEADER_PANEL);
  panel_->SetBackgroundColor(kHeaderBackground);

  CefBoxLayoutSettings row{};
  row.horizontal = true;
  row.between_child_spacing = 6;
  row.inside_border_insets = CefInsets(4, 8, 4, 8);
  CefRefPtr<CefBoxLayout> layout = panel_->SetToBoxLayout(row);

  search_field_ = CefTextfield::CreateTextfield(this);
  search_field_->SetID(ID_SEARCH_FIELD);
  search_field_->SetPlaceholderText("Search logs...");
  search_field_->SetTextColor(kHeaderForeground);
  panel_->AddChildView(search_field_);
  layout->SetFlexForView(search_field_, 1);

  panel_->AddChildView(
      MakeNavButton(this, "Upload Logs", ID_UPLOAD));
  panel_->AddChildView(MakeNavButton(this, "Rankings", ID_RANKINGS));
  panel_->AddChildView(MakeNavButton(this, "Statistics", ID_STATISTICS));
  panel_->AddChildView(MakeNavButton(this, "Armory", ID_ARMORY));

  return panel_;
}

void ChromeHeader::AttachBrowser(CefRefPtr<CefBrowser> browser) {
  browser_ = browser;
}

CefSize ChromeHeader::GetPreferredSize(CefRefPtr<CefView> view) {
  if (view->GetID() == ID_HEADER_PANEL) {
    return CefSize(0, kHeaderHeight);
  }
  return CefSize(0, kHeaderHeight - 8);
}

void ChromeHeader::Navigate(const std::string& url) {
  if (!browser_) {
    return;
  }
  browser_->GetMainFrame()->LoadURL(url);
}

void ChromeHeader::NavigateSearch() {
  if (!search_field_) {
    return;
  }
  const std::string term = search_field_->GetText();
  if (term.empty()) {
    Navigate(std::string(kSiteOrigin) + "/search");
    return;
  }
  const std::string encoded = CefURIEncode(term, /*use_plus=*/true).ToString();
  Navigate(std::string(kSiteOrigin) + "/search?term=" + encoded);
}

void ChromeHeader::OnButtonPressed(CefRefPtr<CefButton> button) {
  CEF_REQUIRE_UI_THREAD();
  switch (button->GetID()) {
    case ID_UPLOAD:
      Navigate(std::string(kSiteOrigin) + "/upload");
      break;
    case ID_RANKINGS:
      Navigate(std::string(kSiteOrigin) + "/rankings");
      break;
    case ID_STATISTICS:
      Navigate(std::string(kSiteOrigin) + "/statistics");
      break;
    case ID_ARMORY:
      Navigate(std::string(kSiteOrigin) + "/armory");
      break;
    default:
      break;
  }
}

bool ChromeHeader::OnKeyEvent(CefRefPtr<CefTextfield> textfield,
                              const CefKeyEvent& event) {
  CEF_REQUIRE_UI_THREAD();
  (void)textfield;
  if (event.type == KEYEVENT_KEYDOWN && event.windows_key_code == 0x0D) {
    NavigateSearch();
    return true;
  }
  return false;
}
