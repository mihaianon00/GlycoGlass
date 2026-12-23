// SPDX-License-Identifier: GPL-3.0-only
#include "app/preview.h"
#include "ui/canvas.h"
#include "ui/layered.h"
#include <dwmapi.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
static constexpr float kThumb = 122, kTop = 30, kGap = 8, kEdge = 10;
std::vector<PreviewCard> preview_layout(const std::vector<SIZE>& v, float max_w) {
  std::vector<float> w; float sum = 2 * kEdge - kGap; for (auto& z : v) { float a = z.cy > 0 ? float(z.cx) / z.cy : 1.6f; w.push_back(std::clamp(kThumb * a, 110.f, 226.f)); sum += w.back() + 12 + kGap; } float k = sum > max_w && sum > 0 ? max_w / sum : 1; std::vector<PreviewCard> r; float x = kEdge * k;
  for (size_t i = 0; i < v.size(); ++i) { float cw = (w[i] + 12) * k, tw = w[i] * k, th = kThumb * k; float a = v[i].cy > 0 ? float(v[i].cx) / v[i].cy : 1.6f, fw = std::min(tw, th * a), fh = fw / a; r.push_back({{x, kEdge * k, cw, kTop + th + 8}, {x + (cw - fw) / 2, kEdge * k + kTop + (th - fh) / 2, fw, fh}, {x + cw - 27, kEdge * k + 4, 22, 22}}); x += cw + kGap * k; } return r;
}
void Preview::open(const std::vector<HWND>& v, const std::wstring& app, POINT top, const Theme& t, BarSide side) {
  close(); src_.assign(v.begin(), v.begin() + ptrdiff_t(std::min<size_t>(v.size(), all_ ? 10 : 6))); if (src_.empty()) return; t_ = t; app_ = app; s_ = scale_at(top); auto m = monitor_at(top);
  static bool once = [] { WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"DL-preview"; c.hCursor = LoadCursorW(nullptr, IDC_ARROW); RegisterClassW(&c); return true; }(); (void)once;
  h_ = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"DL-preview", L"", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, GetModuleHandleW(nullptr), this); if (!h_) return; int corner = 2; DwmSetWindowAttribute(h_, 33, &corner, sizeof corner); COLORREF edge = RGB(60, 74, 92); DwmSetWindowAttribute(h_, 34, &edge, sizeof edge);
  std::vector<SIZE> z; std::vector<HWND> ok; for (auto w : src_) { HANDLE k = nullptr; SIZE q{16, 10}; if (IsWindow(w) && SUCCEEDED(DwmRegisterThumbnail(h_, w, &k))) { if (FAILED(DwmQueryThumbnailSourceSize(k, &q)) || q.cx < 8 || q.cy < 8) q = {16, 10}; ok.push_back(w); live_.push_back(k); z.push_back(q); } } src_ = ok; if (ok.empty()) { close(); return; }
  cards_ = preview_layout(z, m.w / s_ - 24); w_ = int((cards_.back().card.x + cards_.back().card.w + kEdge) * s_); hh_ = int((cards_[0].card.y + cards_[0].card.h + kEdge) * s_); auto at = all_ ? RectI{m.x + (m.w - w_) / 2, m.y + (m.h - hh_) / 2, w_, hh_} : beside(side, top, {w_, hh_}, m, -int(8 * s_));
  for (size_t i = 0; i < live_.size(); ++i) { auto& r = cards_[i].thumb; DWM_THUMBNAIL_PROPERTIES p{}; p.dwFlags = DWM_TNP_RECTDESTINATION | DWM_TNP_VISIBLE | DWM_TNP_OPACITY; p.fVisible = TRUE; p.opacity = 255; p.rcDestination = {LONG(r.x * s_), LONG(r.y * s_), LONG((r.x + r.w) * s_), LONG((r.y + r.h) * s_)}; DwmUpdateThumbnailProperties(live_[i], &p); }
  draw(); SetWindowPos(h_, HWND_TOPMOST, at.x, at.y, w_, hh_, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}
void Preview::open_all(const std::vector<HWND>& v, const Theme& t) { all_ = true; open(v, L"", {0, 0}, t); all_ = false; if (h_) { hot_ = src_.size() > 1 ? 1 : 0; draw(); } }
void Preview::next() { if (h_ && !src_.empty()) { hot_ = (hot_ + 1) % int(src_.size()); draw(); } }
void Preview::close() { for (auto k : live_) DwmUnregisterThumbnail(k); live_.clear(); cards_.clear(); src_.clear(); px_ = {}; hot_ = -1; in_ = false; if (HWND h = std::exchange(h_, nullptr)) { SetWindowLongPtrW(h, GWLP_USERDATA, 0); DestroyWindow(h); } }
bool Preview::under_mouse() const { POINT p; RECT r; return h_ && GetCursorPos(&p) && GetWindowRect(h_, &r) && PtInRect(&r, p); }
void Preview::draw() {
  if (!h_) return; Canvas c(w_, hh_, s_, t_.font); c.fill({0, 0, c.w(), c.h()}, 0, t_.bright ? 0xFBE9F1FF : 0x0D1826FF);
  for (size_t i = 0; i < cards_.size(); ++i) { auto& k = cards_[i]; bool on = int(i) == hot_; if (on) c.fill(k.card, 12, with_alpha(t_.ink, .13f)); wchar_t b[200] = L""; GetWindowTextW(src_[i], b, 200); std::wstring n = *b ? b : app_; c.text(n, {k.card.x + 9, k.card.y + 4, k.card.w - (on ? 42 : 18), 22}, {12.5f, t_.ink, 600}); if (on) { if (hot_x_) c.fill(k.close, 7, 0xD13438FF); c.glyph(0xE8BB, k.close, 9.5f, t_.ink); } }
  px_ = c.pixels(); InvalidateRect(h_, nullptr, FALSE);
}
int Preview::hit(LPARAM l, bool& x) const { float a = GET_X_LPARAM(l) / s_, b = GET_Y_LPARAM(l) / s_; auto in = [&](const RectF& r) { return a >= r.x && a < r.x + r.w && b >= r.y && b < r.y + r.h; }; x = false; for (size_t i = 0; i < cards_.size(); ++i) if (in(cards_[i].card)) { x = in(cards_[i].close); return int(i); } return -1; }
LRESULT CALLBACK Preview::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams)); auto* p = reinterpret_cast<Preview*>(GetWindowLongPtrW(h, GWLP_USERDATA)); if (!p) return DefWindowProcW(h, m, w, l);
  switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT s; HDC d = BeginPaint(h, &s); if (!p->px_.empty()) { BITMAPINFO b{}; b.bmiHeader = {sizeof(BITMAPINFOHEADER), p->w_, -p->hh_, 1, 32, BI_RGB}; SetDIBitsToDevice(d, 0, 0, DWORD(p->w_), DWORD(p->hh_), 0, 0, 0, UINT(p->hh_), p->px_.data(), &b, DIB_RGB_COLORS); } EndPaint(h, &s); return 0; }
    case WM_MOUSEMOVE: { if (!p->in_) { p->in_ = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); if (p->ev_.hover) p->ev_.hover(true); } bool x; int i = p->hit(l, x); if (i != p->hot_ || x != p->hot_x_) { p->hot_ = i; p->hot_x_ = x; p->draw(); } return 0; }
    case WM_MOUSELEAVE: p->in_ = false; p->hot_ = -1; p->draw(); if (p->ev_.hover) p->ev_.hover(false); return 0;
    case WM_LBUTTONUP: { bool x; int i = p->hit(l, x); if (i < 0) return 0; HWND t = p->src_[size_t(i)]; auto f = x ? p->ev_.close : p->ev_.pick; p->close(); if (f) f(t); return 0; }
    case WM_MBUTTONUP: { bool x; int i = p->hit(l, x); if (i < 0) return 0; HWND t = p->src_[size_t(i)]; auto f = p->ev_.close; p->close(); if (f) f(t); return 0; }
    case WM_CLOSE: return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
