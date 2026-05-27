#include "upload/cookie_sync.h"

#include "include/base/cef_callback.h"
#include "include/cef_cookie.h"
#include "include/cef_waitable_event.h"

#include <sstream>

namespace ascensionlogs {

namespace {

class CookieVisitor : public CefCookieVisitor {
 public:
  CookieVisitor(const std::string& url, std::ostringstream* out, CefRefPtr<CefWaitableEvent> done)
      : url_(url), out_(out), done_(done) {}

  bool Visit(const CefCookie& cookie,
             int count,
             int total,
             bool& deleteCookie) override {
    (void)deleteCookie;
    CefString name(&cookie.name);
    CefString value(&cookie.value);
    if (!out_->str().empty()) {
      *out_ << "; ";
    }
    *out_ << name.ToString() << '=' << value.ToString();
    if (total == 0 || count + 1 >= total) {
      done_->Signal();
    }
    return true;
  }

 private:
  std::string url_;
  std::ostringstream* out_;
  CefRefPtr<CefWaitableEvent> done_;
  IMPLEMENT_REFCOUNTING(CookieVisitor);
};

}  // namespace

std::string CookieSync::CookieHeaderForUrl(const std::string& url) {
  std::ostringstream header;
  CefRefPtr<CefWaitableEvent> done =
      CefWaitableEvent::CreateWaitableEvent(true, false);
  CefRefPtr<CookieVisitor> visitor(new CookieVisitor(url, &header, done));
  CefCookieManager::GetGlobalManager(nullptr)->VisitUrlCookies(url, true, visitor);
  done->Wait();
  return header.str();
}

}  // namespace ascensionlogs
