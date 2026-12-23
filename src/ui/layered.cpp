// SPDX-License-Identifier: GPL-3.0-only
#include "ui/layered.h"
#include "core/app_name.h"
#include <shellscalingapi.h>
bool Layered::create(const wchar_t* title, DWORD ex, RectI r, Proc p) {
  static ATOM a = [] { WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = kAppName; c.hCursor = LoadCursorW(nullptr, IDC_ARROW); c.style = CS_DBLCLKS; return RegisterClassW(&c); }(); (void)a;
  destroy(); p_ = std::move(p); return CreateWindowExW(WS_EX_LAYERED | WS_EX_TOOLWINDOW | ex, kAppName, title, WS_POPUP, r.x, r.y, r.w, r.h, nullptr, nullptr, GetModuleHandleW(nullptr), this) != nullptr;
}
LRESULT CALLBACK Layered::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_NCCREATE) { auto* t = static_cast<Layered*>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams); t->h_ = h; SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(t)); }
  auto* t = reinterpret_cast<Layered*>(GetWindowLongPtrW(h, GWLP_USERDATA));
  if (t && t->p_) if (auto r = t->p_(h, m, w, l)) return *r;
  return DefWindowProcW(h, m, w, l);
}
void Layered::present(Canvas& c, POINT at, BYTE alpha) {
  if (!h_) return; HDC scr = GetDC(nullptr), dc = CreateCompatibleDC(scr); BITMAPINFO bi{}; bi.bmiHeader = {sizeof(BITMAPINFOHEADER), c.pw(), -c.ph(), 1, 32, BI_RGB}; void* bits = nullptr;
  if (HBITMAP b = CreateDIBSection(scr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0)) {
    c.read(bits, c.pw() * 4); auto old = SelectObject(dc, b); SIZE sz{c.pw(), c.ph()}; POINT zero{}; BLENDFUNCTION f{AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
    UpdateLayeredWindow(h_, scr, &at, &sz, dc, &zero, 0, &f, ULW_ALPHA); SelectObject(dc, old); DeleteObject(b);
  }
  DeleteDC(dc); ReleaseDC(nullptr, scr);
}
void Layered::shift(POINT at, BYTE a) { if (!h_) return; BLENDFUNCTION f{AC_SRC_OVER, 0, a, AC_SRC_ALPHA}; UpdateLayeredWindow(h_, nullptr, &at, nullptr, nullptr, nullptr, 0, &f, ULW_ALPHA); }
void Layered::show(bool on) { if (h_) ShowWindow(h_, on ? SW_SHOWNOACTIVATE : SW_HIDE); }
void Layered::destroy() { if (h_) { auto h = h_; h_ = nullptr; SetWindowLongPtrW(h, GWLP_USERDATA, 0); DestroyWindow(h); } p_ = nullptr; }
static RectI g_screen; static float g_scale = 0; void pretend_screen(int w, int h, float s) { g_screen = {0, 0, w, h}; g_scale = s; }
float scale_at(POINT p) { if (g_scale > 0) return g_scale; UINT x = 96, y; GetDpiForMonitor(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), MDT_EFFECTIVE_DPI, &x, &y); return x / 96.f; }
static MONITORINFO info(POINT p) { MONITORINFO m{sizeof m}; GetMonitorInfoW(MonitorFromPoint(p, MONITOR_DEFAULTTONEAREST), &m); return m; }
static RectI conv(RECT r) { return {r.left, r.top, r.right - r.left, r.bottom - r.top}; }
RectI monitor_at(POINT p) { return g_scale > 0 ? g_screen : conv(info(p).rcMonitor); } RectI work_area_at(POINT p) { return g_scale > 0 ? g_screen : conv(info(p).rcWork); }
