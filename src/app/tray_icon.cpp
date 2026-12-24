// SPDX-License-Identifier: GPL-3.0-only
#include "app/tray_icon.h"
#include "app/pieces.h"
#include "core/app_name.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include "ui/canvas.h"
#include <shellapi.h>
TrayText tray_text(const Snapshot& s, const Settings& set, bool lost, int64_t now) {
  auto dark = find_theme(""); auto g = glance(s, set, dark, lost, set.bar.discreet, now); TrayText t; if (lost) { t.value = L"!"; t.color = dark.high; t.tip = std::wstring(kAppName) + L": " + ro::kNoGuard; return t; }
  t.value = g.none || g.struck ? L"–" : g.value == ro::kHidden ? L"•" : g.value; t.color = g.none || g.struck ? 0xD0D8E0FF : g.value == ro::kHidden ? 0xFFFFFFFF : g.color;
  t.tip = std::wstring(kAppName) + L": " + g.value + (g.none || g.value == ro::kHidden ? std::wstring() : std::wstring(L" ") + unit_text(set.mmol) + L", " + fill(ro::kAgo, g.age)) + L". " + (g.warn.empty() ? ro::kTrayOn : g.warn); if (t.tip.size() > 127) t.tip.resize(127); return t;
}
std::vector<uint32_t> draw_tray(const TrayText& t, int px) {
  Canvas c(px, px, float(px) / 32, L"Segoe UI Variable Display"); c.fill({0, 3, 32, 26}, 7, 0x0B1624FF); c.stroke({.5f, 3.5f, 31, 25}, 6.5f, with_alpha(t.color, .7f), 1); TextStyle s{19, t.color, 750, Align::Center}; while (s.size > 9 && c.measure(t.value, s) > 27) s.size -= .5f; c.text(t.value, {0, 3, 32, 26}, s); return c.pixels();
}
static HICON make(const TrayText& t) {
  int px = std::clamp(GetSystemMetricsForDpi(SM_CXSMICON, GetDpiForSystem()), 16, 64); auto v = draw_tray(t, px); BITMAPV5HEADER h{sizeof h, px, -px, 1, 32, BI_BITFIELDS}; h.bV5RedMask = 0xFF0000; h.bV5GreenMask = 0xFF00; h.bV5BlueMask = 0xFF; h.bV5AlphaMask = 0xFF000000; void* b = nullptr; HDC dc = GetDC(nullptr); HBITMAP col = CreateDIBSection(dc, reinterpret_cast<BITMAPINFO*>(&h), DIB_RGB_COLORS, &b, nullptr, 0), mask = CreateBitmap(px, px, 1, 1, nullptr); ReleaseDC(nullptr, dc); HICON r = nullptr;
  if (col && mask) { memcpy(b, v.data(), v.size() * 4); ICONINFO i{TRUE, 0, 0, mask, col}; r = CreateIconIndirect(&i); } if (col) DeleteObject(col); if (mask) DeleteObject(mask); return r;
}
void TrayIcon::show(HWND owner, UINT msg, const TrayText& t, const wchar_t* say) {
  if (on_ && t == was_ && !say) return; h_ = owner; HICON next = make(t); NOTIFYICONDATAW n{sizeof n}; n.hWnd = owner; n.uID = 1; n.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP | NIF_SHOWTIP; n.uCallbackMessage = msg; n.hIcon = next; wcscpy_s(n.szTip, t.tip.c_str());
  if (say) { n.uFlags |= NIF_INFO; n.dwInfoFlags = NIIF_NONE | NIIF_NOSOUND; wcsncpy_s(n.szInfo, say, _TRUNCATE); wcscpy_s(n.szInfoTitle, kAppName); }
  if (!on_) { if (Shell_NotifyIconW(NIM_ADD, &n)) { on_ = true; n.uVersion = NOTIFYICON_VERSION_4; Shell_NotifyIconW(NIM_SETVERSION, &n); } } else if (!Shell_NotifyIconW(NIM_MODIFY, &n)) on_ = false;
  if (icon_) DestroyIcon(icon_); icon_ = next; if (on_) was_ = t;
}
void TrayIcon::hide() { if (on_) { NOTIFYICONDATAW n{sizeof n}; n.hWnd = h_; n.uID = 1; Shell_NotifyIconW(NIM_DELETE, &n); } on_ = false; was_ = {}; if (icon_) DestroyIcon(icon_); icon_ = nullptr; }
