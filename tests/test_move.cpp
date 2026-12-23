// SPDX-License-Identifier: GPL-3.0-only
// Mutarea directă a widgetului cu mouse-ul, fără modul de editare. Ferestrele stau în afara ecranului.
#include "check.h"
#include "app/widget_window.h"
#include <windowsx.h>
#include <cmath>
struct Mv { WidgetEvents ev; int moved = 0, opened = 0; RectI got; Settings set; std::unique_ptr<WidgetWindow> w; float s = scale_at({0, 0});
  explicit Mv(bool locked = false) { ev.moved = [this](size_t, RectI r) { ++moved; got = r; }; ev.open = [this](size_t) { ++opened; }; set.widgets = default_layout(Therapy::Pens); auto& x = set.widgets[0]; x.rc = {-8000, 160, 560, 366}; x.locked = locked; w = std::make_unique<WidgetWindow>(0, &ev); w->set(x, set, false, false, -1); }
  void at(UINT m, int x, int y) { POINT p{LONG(std::lround((-8000 + x) * s)), LONG(std::lround((160 + y) * s))}; ScreenToClient(w->hwnd(), &p); SendMessageW(w->hwnd(), m, m == WM_LBUTTONUP ? 0 : MK_LBUTTON, MAKELPARAM(p.x, p.y)); }
  RECT rc() { RECT r; GetWindowRect(w->hwnd(), &r); return r; } };
TEST(move_drag_moves_and_snaps) { Mv m; m.at(WM_LBUTTONDOWN, 100, 60); m.at(WM_MOUSEMOVE, 130, 70); m.at(WM_MOUSEMOVE, 161, 95); CHECK(std::abs(m.rc().left - LONG((-8000 + 61) * m.s)) <= 1); CHECK(m.moved == 0); m.at(WM_LBUTTONUP, 161, 95); CHECK(m.moved == 1); CHECK(m.got == RectI{-7936, 192, 560, 366}); CHECK(GetCapture() != m.w->hwnd()); }
TEST(move_small_shake_is_a_click) { Mv m; m.at(WM_LBUTTONDOWN, 100, 60); m.at(WM_MOUSEMOVE, 101, 61); m.at(WM_LBUTTONUP, 101, 61); CHECK(m.moved == 0); CHECK(m.rc().left == LONG(-8000 * m.s)); SendMessageW(m.w->hwnd(), WM_LBUTTONDBLCLK, 0, 0); CHECK(m.opened == 1); }
TEST(move_locked_stays) { Mv m(true); m.at(WM_LBUTTONDOWN, 100, 60); m.at(WM_MOUSEMOVE, 200, 160); m.at(WM_LBUTTONUP, 200, 160); CHECK(m.moved == 0); CHECK(m.rc().left == LONG(-8000 * m.s)); }
TEST(move_without_press_does_nothing) { Mv m; m.at(WM_MOUSEMOVE, 200, 160); CHECK(m.moved == 0); CHECK(m.rc().left == LONG(-8000 * m.s)); }
TEST(move_widget_stays_under_opened_panels) {  // graficul deschis din bară nu are voie să ajungă sub widget
  WidgetEvents ev; WidgetWindow w(0, &ev); Settings s; s.widgets = default_layout(Therapy::Pens); auto x = s.widgets[0]; x.on_top = true; x.rc = {-20000, 100, 320, 200}; w.set(x, s, false, false, -1); Layered top; CHECK(top.create(L"", WS_EX_TOPMOST | WS_EX_NOACTIVATE, {-20000, 100, 50, 50}, nullptr)); top.show(true); SetWindowPos(top.hwnd(), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  w.place(); bool above = false; for (HWND h = GetWindow(w.hwnd(), GW_HWNDPREV); h; h = GetWindow(h, GW_HWNDPREV)) above |= h == top.hwnd(); CHECK(above); }
