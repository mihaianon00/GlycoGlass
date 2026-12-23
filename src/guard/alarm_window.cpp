// SPDX-License-Identifier: GPL-3.0-only
#include "guard/alarm_window.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include <windowsx.h>
#include <algorithm>
static constexpr uint32_t kRed = 0xFF6B78FF, kAmber = 0xFFC65AFF, kGrey = 0xB9C6D2FF, kMint = 0x5CF0D8FF, kWhite = 0xFFFFFFFF, kSoft = 0xC9D3DDFF;
static constexpr wchar_t kFont[] = L"Segoe UI Variable Display";
static uint32_t color_of(const CardText& c, const Snapshot& s) { return c.red ? kRed : s.alarm.kind == AlarmKind::NoData ? kGrey : s.alarm.kind == AlarmKind::None || (c.kind == CardText::Pill) ? kMint : kAmber; }
RectF alarm_size(const CardText& c) {
  if (c.kind == CardText::Pill) return {0, 0, c.detail.empty() ? 380.f : 520.f, c.detail.empty() ? 60.f : 104.f};
  return {0, 0, 760, c.kind == CardText::LowCard ? 322.f : 206.f};
}
std::vector<RectF> alarm_buttons(const CardText& c) {
  if (c.kind == CardText::LowCard) return {{30, 252, 236, 44}, {278, 252, 168, 44}};
  if (c.kind == CardText::Card) return {{30, 138, 236, 44}};
  return {};
}
static void mini_graph(Canvas& c, RectF r, const Snapshot& s, const Settings& set, uint32_t col) {
  if (s.last24h.size() < 3) return; int64_t t1 = s.last24h.back().t_ms, t0 = t1 - 90 * kMinute; int lo = set.target_lo, hi = set.target_hi; for (auto& x : s.last24h) if (x.t_ms >= t0) { lo = std::min(lo, x.mgdl); hi = std::max(hi, x.mgdl); }
  auto Y = [&](int v) { return r.y + r.h * float(hi - v) / float(hi - lo); }; auto X = [&](int64_t t) { return r.x + r.w * float(double(t - t0) / double(t1 - t0)); };
  c.fill({r.x, Y(set.target_hi), r.w, Y(set.target_lo) - Y(set.target_hi)}, 4, 0x5CF0D822); c.line({r.x, Y(set.target_hi)}, {r.x + r.w, Y(set.target_hi)}, 0xFFFFFF44, 1, true); c.line({r.x, Y(set.target_lo)}, {r.x + r.w, Y(set.target_lo)}, 0xFFFFFF44, 1, true);
  std::vector<Pt> p; for (auto& x : s.last24h) if (x.t_ms >= t0) { if (!p.empty() && x.t_ms - t1 > 0) break; p.push_back({X(x.t_ms), Y(x.mgdl)}); }
  c.path(p, kMint, 2.6f); c.circle(p.back(), 6, kWhite); c.circle(p.back(), 4, col);
}
void draw_alarm(Canvas& c, const CardText& t, const Snapshot& s, const Settings& set) {
  auto col = color_of(t, s); float W = c.w(), H = c.h(); c.fill({0, -40, W, H + 40}, 30, 0x03060BFF); bool hidden = t.value == ro::kHidden;
  if (s.demo) c.text(ro::kDemo, {W - 190, 4, 170, 18}, {11, kGrey, 600, Align::Right});
  if (t.kind == CardText::Pill) {
    c.circle({30, 30}, 6, col); c.text(t.title, {48, 10, W - 68, 40}, {19, kWhite, 700});
    if (!t.detail.empty()) c.text(t.detail, {30, 48, W - 60, 48}, {14, kSoft, 500, Align::Left, Align::Left, false, true});
    return;
  }
  TextStyle big{84, col, 700}; float vw = std::min(210.f, c.measure(t.value, big)); c.text(t.value, {30, 22, vw + 6, 100}, big); float x = t.value.empty() ? 30 : 30 + vw + 22;
  if (!hidden && s.alarm.kind != AlarmKind::NoData && !s.last24h.empty() && s.last24h.back().trend != Trend::Unknown) { draw_arrow(c, {x + 20, 72}, 40, int(s.last24h.back().trend), col); x += 62; }
  bool graph = !hidden && s.alarm.kind != AlarmKind::NoData && s.last24h.size() > 2; float right = graph ? 536.f : W - 30;
  c.text(t.title, {x, 38, right - x, 32}, {21, kWhite, 700}); c.text(t.detail, {x, 70, right - x, 44}, {14.5f, kSoft, 500, Align::Left, Align::Left, false, true});
  if (graph) mini_graph(c, {548, 44, 180, 60}, s, set, col);
  auto b = alarm_buttons(t);
  if (t.kind == CardText::LowCard) {
    struct { const wchar_t *a, *b; } st[] = {{ro::kTake, ro::kTakeHow}, {ro::kWait, ro::kWaitHow}, {ro::kRecheck, ro::kRecheckHow}};
    for (int i = 0; i < 3; ++i) {
      RectF r{30 + i * 237.f, 134, 225, 104}; bool on = t.active_step == i + 1; c.fill(r, 16, on ? 0x2A2F3AFF : 0x171B23FF); if (on) c.stroke({r.x + 1, r.y + 1, r.w - 2, r.h - 2}, 15, col, 1.6f);
      c.circle({r.x + 26, r.y + 26}, 12, on ? col : 0x59616CFF); c.text(std::to_wstring(i + 1), {r.x + 14, r.y + 14, 24, 24}, {13, on ? 0x10131AFFu : kWhite, 700, Align::Center});
      c.text(st[i].a, {r.x + 14, r.y + 44, r.w - 22, 24}, {14.5f, kWhite, 700}); auto how = i == 2 ? st[i].b + format_value(70, set.mmol) : std::wstring(st[i].b); c.text(how, {r.x + 14, r.y + 68, r.w - 22, 22}, {12.8f, kSoft, 500});
    }
  }
  for (size_t i = 0; i < b.size() && i < t.buttons.size(); ++i) { bool p = t.buttons[i].primary; c.fill(b[i], 15, p ? kWhite : 0x252A36FFu); c.text(t.buttons[i].text, b[i], {15, p ? 0x0B0E14FFu : kWhite, 700, Align::Center}); }
  float nx = b.back().x + b.back().w + 14; bool urgent = t.note == ro::kUrgent; c.text(t.note, {nx, b[0].y - 6, W - nx - 22, 56}, {13, urgent ? kWhite : kSoft, urgent ? 700 : 500, Align::Left, Align::Center, false, true});
}
void AlarmWindow::hide() { card_.destroy(); edges(false, 0); cur_ = {}; }
void AlarmWindow::show(const Snapshot& s, const Settings& set, SoundResult snd, int64_t now) {
  auto t = card_text(s, set, snd, now); if (t.kind == CardText::Hidden) { if (card_.hwnd() || edge_visible()) hide(); return; }
  int64_t lt = s.last24h.empty() ? 0 : s.last24h.back().t_ms; bool fresh_window = !card_.hwnd();
  if (fresh_window) { POINT p; GetCursorPos(&p); mon_ = monitor_at(p); s_ = scale_at(p); }
  if (fresh_window || !(t == cur_) || lt != last_t_) {
    auto z = alarm_size(t); int w = int(z.w * s_), h = int(z.h * s_); POINT at{mon_.x + (mon_.w - w) / 2, mon_.y};
    if (fresh_window) card_.create(t.title.c_str(), WS_EX_TOPMOST | WS_EX_NOACTIVATE, {at.x, at.y, w, h}, [this](HWND a, UINT b, WPARAM c, LPARAM d) { return msg(a, b, c, d); });
    SetWindowTextW(card_.hwnd(), (t.title + L". " + t.detail).c_str()); Canvas c(w, h, s_, kFont); draw_alarm(c, t, s, set); card_.present(c, at); card_.show(true); cur_ = t; last_t_ = lt;
  }
  SetWindowPos(card_.hwnd(), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  strong_ = snd != SoundResult::Playing && s.alarm.stage >= 3; edges(t.kind != CardText::Pill && s.alarm.stage >= 2, color_of(t, s));
}
void AlarmWindow::edges(bool on, uint32_t col) {
  if (!on) { for (auto& e : edge_) e.destroy(); edge_color_ = 0; return; }
  if (edge_visible() && edge_color_ == col) return;
  edge_color_ = col; int g = int(34 * s_); RectI r[4] = {{mon_.x, mon_.y, mon_.w, g}, {mon_.x, mon_.y + mon_.h - g, mon_.w, g}, {mon_.x, mon_.y + g, g, mon_.h - 2 * g}, {mon_.x + mon_.w - g, mon_.y + g, g, mon_.h - 2 * g}};
  for (int i = 0; i < 4; ++i) if (!edge_[i].hwnd()) { edge_[i].create(L"", WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, r[i], nullptr); }
  dim_ = true; pulse(); for (auto& e : edge_) e.show(true);
}
void AlarmWindow::pulse() {
  if (!edge_visible()) return; dim_ = !dim_; int g = int(34 * s_); BYTE a = dim_ ? (strong_ ? 70 : 150) : 255;
  for (int i = 0; i < 4; ++i) {
    bool hz = i < 2; int w = hz ? mon_.w : g, h = hz ? g : mon_.h - 2 * g; Canvas c(w, h, 1, kFont); float solid = 5 * s_;
    for (int k = 0; k < g; ++k) {  // plin la margine, apoi se stinge; colțurile iau distanța cea mai mică
      float d = float(k), v = d < solid ? 1.f : .5f * (1 - (d - solid) / (g - solid)) * (1 - (d - solid) / (g - solid)); auto col = with_alpha(edge_color_, v); float q = float(k);
      if (hz) { float y = i == 0 ? q : h - 1 - q; c.fill({q, y, w - 2 * q, 1}, 0, col); c.fill({q, i == 0 ? q : 0.f, 1, g - q}, 0, col); c.fill({w - 1 - q, i == 0 ? q : 0.f, 1, g - q}, 0, col); }
      else c.fill({i == 2 ? q : w - 1 - q, 0, 1, float(h)}, 0, col);
    }
    POINT at{i == 3 ? mon_.x + mon_.w - g : mon_.x, i == 1 ? mon_.y + mon_.h - g : hz ? mon_.y : mon_.y + g}; edge_[i].present(c, at, a);
  }
}
std::optional<LRESULT> AlarmWindow::msg(HWND h, UINT m, WPARAM, LPARAM l) {
  auto hit = [&] { float x = GET_X_LPARAM(l) / s_, y = GET_Y_LPARAM(l) / s_; auto b = alarm_buttons(cur_); for (size_t i = 0; i < b.size() && i < cur_.buttons.size(); ++i) if (x >= b[i].x && y >= b[i].y && x < b[i].x + b[i].w && y < b[i].y + b[i].h) return int(i); return -1; };
  switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_MOUSEMOVE: SetCursor(LoadCursorW(nullptr, hit() >= 0 ? IDC_HAND : IDC_ARROW)); return 0;
    case WM_SETCURSOR: return TRUE;
    case WM_LBUTTONUP: if (int i = hit(); i >= 0) on_({cur_.buttons[i].cmd}); return 0;
    case WM_CLOSE: return 0;  // se închide din butoane, nu din greșeală
  }
  (void)h; return {};
}
