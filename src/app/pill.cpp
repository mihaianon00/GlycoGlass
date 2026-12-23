// SPDX-License-Identifier: GPL-3.0-only
#include "app/pill.h"
#include "app/icon_tile.h"
#include "core/app_name.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include <windowsx.h>
#include <algorithm>
void draw_pill(Canvas& c, const Glance& g, const Theme& t, bool hot) {
  RectF r{.5f, .5f, kPillW - 1, kPillH - 1}; float k = t.neon ? 4.f : kPillH / 2; c.fill(r, k, (t.bright ? 0xFFF4F8u : t.glass) << 8 | (hot ? 0xFC : 0xF0)); c.stroke(r, k, with_alpha(t.neon ? t.accent : t.ink, hot ? .75f : .32f), 1.2f); draw_icon(c, own_icon("hud"), {7, 6, 28, 28}); if (hot) { c.text(ro::kBackToUs, {42, 0, kPillW - 50, kPillH}, {13.5f, t.ink, 700}); return; }
  TextStyle v{g.none ? 14.f : 20.f, g.none ? t.ink : g.color, 750}; v.strike = g.struck; float w = c.measure(g.value, v); c.text(g.value, {42, 0, w + 6, kPillH - 1}, v); float x = 42 + w + 6; if (g.trend >= 0) { draw_arrow(c, {x + 9, kPillH / 2}, 18, g.trend, g.color); x += 24; } c.text(g.warn.empty() ? g.delta : g.warn, {x, 0, kPillW - x - 8, kPillH - 1}, {g.warn.empty() ? 13.f : 12.f, g.warn.empty() ? with_alpha(t.ink, .85f) : t.high, 650});
}
void Pill::set(const Settings& s, bool on) {
  set_ = s; if (!on) { close(); return; } s_ = scale_at({0, 0}); int w = int(kPillW * s_), h = int(kPillH * s_); auto a = work_area_at({0, 0}); auto m = monitor_at({0, 0}); rc_ = s.desk.pill_x >= 0 && s.desk.pill_y >= 0 ? RectI{std::clamp(s.desk.pill_x, m.x, m.x + m.w - w), std::clamp(s.desk.pill_y, m.y, m.y + m.h - h), w, h} : RectI{a.x + a.w - w - int(16 * s_), a.y + a.h - h - int(12 * s_), w, h};
  if (!w_.hwnd()) w_.create(L"Pastila", WS_EX_TOPMOST | WS_EX_NOACTIVATE, rc_, [this](HWND q, UINT u, WPARAM x, LPARAM l) { return msg(q, u, x, l); }); SetWindowDisplayAffinity(w_.hwnd(), s.bar.discreet ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE); draw(); w_.show(!full_);
}
void Pill::close() { menu_.close(); w_.destroy(); hot_ = down_ = false; sig_.clear(); }
void Pill::around(bool f) { if (f == full_) return; full_ = f; if (w_.hwnd()) w_.show(!f); }
void Pill::live(const Snapshot& s, bool lost, int64_t now) { snap_ = s; lost_ = lost; now_ = now; if (!w_.hwnd()) return; auto g = glance(snap_, set_, theme_of(set_), lost_, set_.bar.discreet && !hot_, now_); auto k = g.value + g.delta + g.warn + std::to_wstring(g.trend) + (g.struck ? L"x" : L""); if (k != sig_) { sig_ = k; draw(); } }
void Pill::draw() { if (!w_.hwnd()) return; auto t = theme_of(set_); Canvas c(rc_.w, rc_.h, s_, t.font); draw_pill(c, glance(snap_, set_, t, lost_, set_.bar.discreet && !hot_, now_), t, hot_); w_.present(c, {rc_.x, rc_.y}); }
std::optional<LRESULT> Pill::msg(HWND h, UINT m, WPARAM w, LPARAM) {
  switch (m) { case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_CLOSE: return 0; case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, IDC_HAND)); return TRUE; case WM_MOUSELEAVE: hot_ = false; draw(); return 0;
    case WM_LBUTTONDOWN: down_ = true; moved_ = false; GetCursorPos(&from_); at0_ = {rc_.x, rc_.y}; SetCapture(h); return 0; case WM_CAPTURECHANGED: down_ = false; return 0;
    case WM_MOUSEMOVE: { if (!hot_) { hot_ = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); draw(); } if (!down_ || !(w & MK_LBUTTON)) return 0; POINT p; GetCursorPos(&p); if (!moved_ && std::abs(p.x - from_.x) + std::abs(p.y - from_.y) < int(5 * s_)) return 0; moved_ = true; auto a = monitor_at(p); rc_.x = std::clamp(int(at0_.x + p.x - from_.x), a.x, a.x + a.w - rc_.w); rc_.y = std::clamp(int(at0_.y + p.y - from_.y), a.y, a.y + a.h - rc_.h); SetWindowPos(h, nullptr, rc_.x, rc_.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_LBUTTONUP: { if (!down_) return 0; bool moved = moved_; down_ = moved_ = false; ReleaseCapture(); if (moved) ev_.moved({rc_.x, rc_.y}); else ev_.back(); return 0; }
    case WM_RBUTTONUP: { POINT p; GetCursorPos(&p); open_menu(menu_, p, theme_of(set_), {{kAppName, nullptr}, {ro::kBackToUs, ev_.back, 0xE72B}, {ro::kPickTheme, ev_.themes, 0xE790}, {L"", nullptr, 0, false, true}, {ro::kExit, ev_.quit, 0xE711, false, false, true}}); return 0; } }
  return {};
}
