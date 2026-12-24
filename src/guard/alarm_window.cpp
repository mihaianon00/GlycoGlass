// SPDX-License-Identifier: GPL-3.0-only
#include "guard/alarm_window.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include <windowsx.h>
#include <algorithm>
static constexpr uint32_t kRed = 0xFF6B78FF, kGrey = 0xB9C6D2FF, kOrange = 0xFF9A48FF, kYellow = 0xFFDD5AFF, kMint = 0x4CE36AFF, kWhite = 0xFFFFFFFF, kSoft = 0xC9D3DDFF;
static constexpr wchar_t kFont[] = L"Segoe UI Variable Display";
uint32_t alarm_color(const CardText& c, const Snapshot& s) { return c.red ? kRed : s.alarm.kind == AlarmKind::NoData ? kGrey : s.alarm.kind == AlarmKind::None || c.kind == CardText::Pill ? kMint : c.level >= 2 ? kOrange : kYellow; }
uint32_t edge_color(const CardText& c, const Snapshot& s) { auto k = alarm_color(c, s); return k == kRed ? 0xFF2C3EFF : k == kOrange ? 0xFF7A12FF : k == kYellow ? 0xFFCB14FF : k; }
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
  c.fill({r.x, Y(set.target_hi), r.w, Y(set.target_lo) - Y(set.target_hi)}, 4, 0x4CE36A22); c.line({r.x, Y(set.target_hi)}, {r.x + r.w, Y(set.target_hi)}, 0xFFFFFF44, 1, true); c.line({r.x, Y(set.target_lo)}, {r.x + r.w, Y(set.target_lo)}, 0xFFFFFF44, 1, true);
  std::vector<Pt> p; for (auto& x : s.last24h) if (x.t_ms >= t0) { if (!p.empty() && x.t_ms - t1 > 0) break; p.push_back({X(x.t_ms), Y(x.mgdl)}); }
  c.path(p, kMint, 2.6f); c.circle(p.back(), 6, kWhite); c.circle(p.back(), 4, col);
}
void draw_alarm(Canvas& c, const CardText& t, const Snapshot& s, const Settings& set) {
  auto col = alarm_color(t, s); float W = c.w(), H = c.h(); c.fill({0, -40, W, H + 40}, 30, 0x03060BFF); bool hidden = t.value == ro::kHidden;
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
    auto carbs = carb_words(set); struct { std::wstring a, b; } st[] = {{carbs.take, carbs.how}, {ro::kWait, ro::kWaitHow}, {ro::kRecheck, ro::kRecheckHow}};
    for (int i = 0; i < 3; ++i) {
      RectF r{30 + i * 237.f, 134, 225, 104}; bool on = t.active_step == i + 1; c.fill(r, 16, on ? 0x2A2F3AFF : 0x171B23FF); if (on) c.stroke({r.x + 1, r.y + 1, r.w - 2, r.h - 2}, 15, col, 1.6f);
      c.circle({r.x + 26, r.y + 26}, 12, on ? col : 0x59616CFF); c.text(std::to_wstring(i + 1), {r.x + 14, r.y + 14, 24, 24}, {13, on ? 0x10131AFFu : kWhite, 700, Align::Center});
      c.text(st[i].a, {r.x + 14, r.y + 42, r.w - 18, 24}, {14.2f, kWhite, 700}); auto how = i == 2 ? st[i].b + format_value(70, set.mmol) : std::wstring(st[i].b); c.text(how, {r.x + 14, r.y + 66, r.w - 20, 36}, {12.4f, kSoft, 500, Align::Left, Align::Left, false, true});
    }
  }
  for (size_t i = 0; i < b.size() && i < t.buttons.size(); ++i) { bool p = t.buttons[i].primary; c.fill(b[i], 15, p ? kWhite : 0x252A36FFu); c.text(t.buttons[i].text, b[i], {15, p ? 0x0B0E14FFu : kWhite, 700, Align::Center}); }
  float nx = b.back().x + b.back().w + 14; bool urgent = t.note == ro::kUrgent; c.text(t.note, {nx, b[0].y - 6, W - nx - 22, 56}, {13, urgent ? kWhite : kSoft, urgent ? 700 : 500, Align::Left, Align::Center, false, true});
}
// Panoul mare: cifra, ce se întâmplă, pașii la glicemie mică și butoanele. Atât.
RectF full_size(const CardText& c) { return {0, 0, 1000, c.kind == CardText::LowCard ? 640.f : 500.f}; }
std::vector<RectF> full_buttons(const CardText& c) { float y = full_size(c).h - 112; if (c.kind == CardText::LowCard) return {{500 - 330, y, 320, 62}, {500 + 10, y, 320, 62}}; return {{500 - 170, y, 340, 62}}; }
void draw_full(Canvas& c, const CardText& t, const Snapshot& s, const Settings& set, bool hotkey) {
  auto col = alarm_color(t, s), edge = edge_color(t, s); float W = c.w(), H = c.h(), m = W / 2; c.fill({0, 0, W, H}, 40, 0x07090EFF); c.stroke({3, 3, W - 6, H - 6}, 38, edge, 5); const bool low = t.kind == CardText::LowCard;
  if (s.demo) c.text(ro::kTryNote, {m - 200, 14, 400, 22}, {13, kGrey, 650, Align::Center}); c.text(t.title, {40, 36, W - 80, 50}, {34, kWhite, 750, Align::Center});
  TextStyle big{176, col, 750}; const bool arrow = t.value != ro::kHidden && !s.last24h.empty() && s.last24h.back().trend != Trend::Unknown; float vw = c.measure(t.value, big), a = arrow ? 130.f : 0, x = m - (vw + a) / 2; c.glow({m, 190}, 260, with_alpha(edge, .26f)); c.text(t.value, {x, 82, vw + 10, 208}, big); if (arrow) draw_arrow(c, {x + vw + 82, 190}, 92, int(s.last24h.back().trend), col);
  c.text(t.detail, {60, 292, W - 120, 32}, {19, kWhite, 600, Align::Center}); float y = 340;
  if (low) {
    auto carbs = carb_words(set); struct { std::wstring a, b; } st[] = {{carbs.take, carbs.how}, {ro::kWait, ro::kWaitHow}, {ro::kRecheck, ro::kRecheckHow}};
    for (int i = 0; i < 3; ++i) { RectF q{60 + float(i) * 300, y, 280, 96}; bool on = t.active_step == i + 1; c.fill(q, 18, on ? 0x2B1B22FF : 0x151920FF); if (on) c.stroke({q.x + 1, q.y + 1, q.w - 2, q.h - 2}, 17, edge, 2); c.circle({q.x + 28, q.y + 30}, 14, on ? edge : 0x59616CFF); c.text(std::to_wstring(i + 1), {q.x + 14, q.y + 17, 28, 26}, {15, kWhite, 750, Align::Center}); { TextStyle z{17.5f, kWhite, 700}; while (z.size > 12 && c.measure(st[i].a, z) > q.w - 60) z.size -= .25f; c.text(st[i].a, {q.x + 52, q.y + 16, q.w - 58, 28}, z); } auto how = i == 2 ? st[i].b + format_value(70, set.mmol) : std::wstring(st[i].b); c.text(how, {q.x + 18, q.y + 50, q.w - 28, 42}, {14.2f, kSoft, 500, Align::Left, Align::Left, false, true}); }
    y += 112; }
  c.text(t.note, {80, y, W - 160, 58}, {18, t.note == ro::kUrgent ? kWhite : kSoft, t.note == ro::kUrgent ? 700 : 550, Align::Center, Align::Center, false, true});
  auto b = full_buttons(t); for (size_t i = 0; i < b.size() && i < t.buttons.size(); ++i) { bool p = t.buttons[i].primary || !low; c.fill(b[i], 20, p ? kWhite : 0x262C38FF); c.text(t.buttons[i].text, b[i], {19, p ? 0x0B0E14FFu : kWhite, 750, Align::Center}); }
  if (hotkey) c.text(ro::kFullKeys, {60, H - 40, W - 120, 22}, {13.5f, kGrey, 500, Align::Center});
}
static LRESULT CALLBACK shade_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_ERASEBKGND) { auto c = uint32_t(GetWindowLongPtrW(h, GWLP_USERDATA)); RECT r; GetClientRect(h, &r); HBRUSH b = CreateSolidBrush(RGB(c >> 24, c >> 16 & 255, c >> 8 & 255)); FillRect(HDC(w), &r, b); DeleteObject(b); return 1; }
  if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATEANDEAT; if (m == WM_CLOSE) return 0; return DefWindowProcW(h, m, w, l);
}
void Shade::show(RectI r, uint32_t rgb, BYTE a) {
  if (!h_) { static ATOM k = [] { WNDCLASSW c{}; c.lpfnWndProc = shade_proc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"DL-umbra"; c.hCursor = LoadCursorW(nullptr, IDC_ARROW); return RegisterClassW(&c); }(); (void)k;
    h_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"DL-umbra", L"", WS_POPUP, r.x, r.y, r.w, r.h, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr); if (!h_) return; SetLayeredWindowAttributes(h_, 0, a, LWA_ALPHA); rgb_ = 0; tint(rgb); ShowWindow(h_, SW_SHOWNOACTIVATE); }
  SetWindowPos(h_, HWND_TOPMOST, r.x, r.y, r.w, r.h, SWP_NOACTIVATE); tint(rgb);
}
void Shade::tint(uint32_t rgb) { if (!h_ || rgb == rgb_) return; rgb_ = rgb; SetWindowLongPtrW(h_, GWLP_USERDATA, LONG_PTR(rgb)); InvalidateRect(h_, nullptr, TRUE); }
void Shade::hide() { if (h_) DestroyWindow(h_); h_ = nullptr; rgb_ = 0; }
void AlarmWindow::hide() { if (key_) { UnregisterHotKey(full_.hwnd(), 1); key_ = false; } card_.destroy(); full_.destroy(); shade_.hide(); edges(0, 0); cur_ = {}; }
static uint32_t shade_of(uint32_t edge, bool dim) { auto k = [&](int s) { return uint32_t(float(edge >> s & 255) * (dim ? .10f : .24f)); }; return k(24) << 24 | k(16) << 16 | k(8) << 8 | 255; }
void AlarmWindow::take_screen(const CardText& t, const Snapshot& s, const Settings& set) {  // peste joc sau lucru, pe monitorul unde e omul
  auto z = full_size(t); fs_ = std::min({s_, mon_.w / (z.w + 60), mon_.h / (z.h + 40)}); int w = int(z.w * fs_), h = int(z.h * fs_); POINT at{mon_.x + (mon_.w - w) / 2, mon_.y + (mon_.h - h) / 2}; bool now = !full_.hwnd();
  if (now) { ClipCursor(nullptr); shade_.show(mon_, shade_of(edge_color(t, s), false), 226); full_.create(t.title.c_str(), WS_EX_TOPMOST | WS_EX_NOACTIVATE, {at.x, at.y, w, h}, [this](HWND a, UINT b, WPARAM c, LPARAM d) { return msg(a, b, c, d); }); key_ = RegisterHotKey(full_.hwnd(), 1, MOD_CONTROL | MOD_ALT | MOD_NOREPEAT, 'A') != FALSE; }
  SetWindowTextW(full_.hwnd(), (t.title + L". " + t.value + L". " + t.detail).c_str()); Canvas c(w, h, fs_, kFont); draw_full(c, t, s, set, key_); full_.present(c, at); if (now) full_.show(true);
}
void AlarmWindow::show(const Snapshot& s, const Settings& set, SoundResult snd, int64_t now) {
  auto t = card_text(s, set, snd, now); if (t.kind == CardText::Hidden) { if (card_.hwnd() || full() || edge_visible()) hide(); return; }
  const auto look = look_of(s.alarm, set.alarms); const bool big = look.full && t.kind != CardText::Pill; int64_t lt = s.last24h.empty() ? 0 : s.last24h.back().t_ms; bool fresh_window = !card_.hwnd() && !full();
  if (fresh_window) { POINT p; GetCursorPos(&p); mon_ = monitor_at(p); s_ = scale_at(p); }
  const bool changed = fresh_window || big != full() || !(t == cur_) || lt != last_t_;
  if (big) { card_.destroy(); if (changed) take_screen(t, s, set); SetWindowPos(shade_.hwnd(), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); SetWindowPos(full_.hwnd(), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); }
  else {
    if (full()) { if (key_) { UnregisterHotKey(full_.hwnd(), 1); key_ = false; } full_.destroy(); shade_.hide(); }
    if (changed) {
      auto z = alarm_size(t); int w = int(z.w * s_), h = int(z.h * s_); POINT at{mon_.x + (mon_.w - w) / 2, mon_.y};
      if (!card_.hwnd()) card_.create(t.title.c_str(), WS_EX_TOPMOST | WS_EX_NOACTIVATE, {at.x, at.y, w, h}, [this](HWND a, UINT b, WPARAM c, LPARAM d) { return msg(a, b, c, d); });
      SetWindowTextW(card_.hwnd(), (t.title + L". " + t.detail).c_str()); Canvas c(w, h, s_, kFont); draw_alarm(c, t, s, set); card_.present(c, at); card_.show(true);
    }
    SetWindowPos(card_.hwnd(), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  }
  cur_ = t; last_t_ = lt; strong_ = snd != SoundResult::Playing && look.sound == 2; edges(t.kind == CardText::Pill ? 0 : look.edge, edge_color(t, s));
}
static int edge_px(int kind, float s) { return int((kind == 1 ? 18 : kind == 2 ? 40 : 64) * s); }
void AlarmWindow::edges(int kind, uint32_t col) {
  if (!kind) { for (auto& e : edge_) e.destroy(); edge_color_ = 0; edge_kind_ = 0; return; }
  if (edge_visible() && edge_color_ == col && edge_kind_ == kind) return;
  if (edge_kind_ != kind) for (auto& e : edge_) e.destroy();
  edge_color_ = col; edge_kind_ = kind; int g = edge_px(kind, s_); RectI r[4] = {{mon_.x, mon_.y, mon_.w, g}, {mon_.x, mon_.y + mon_.h - g, mon_.w, g}, {mon_.x, mon_.y + g, g, mon_.h - 2 * g}, {mon_.x + mon_.w - g, mon_.y + g, g, mon_.h - 2 * g}};
  for (int i = 0; i < 4; ++i) if (!edge_[i].hwnd()) { edge_[i].create(L"", WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, r[i], nullptr); }
  dim_ = true; pulse(); for (auto& e : edge_) e.show(true);
}
void draw_edge(Canvas& c, int side, int g, float solid, uint32_t col) {  // plin la margine, apoi se stinge; colțurile iau distanța cea mai mică
  const float w = c.w(), h = c.h(); for (int k = 0; k < g; ++k) {
    float d = float(k), v = d < solid ? 1.f : .62f * (1 - (d - solid) / (g - solid)) * (1 - (d - solid) / (g - solid)); auto q = with_alpha(col, v);
    if (side < 2) { float y = side == 0 ? d : h - 1 - d; c.fill({d, y, w - 2 * d, 1}, 0, q); c.fill({d, side == 0 ? d : 0.f, 1, g - d}, 0, q); c.fill({w - 1 - d, side == 0 ? d : 0.f, 1, g - d}, 0, q); }
    else c.fill({side == 2 ? d : w - 1 - d, 0, 1, h}, 0, q); }
}
void AlarmWindow::pulse() {  // de două ori pe secundă: o clipire pe secundă, destul de rară ca să nu fie periculoasă pentru cine are epilepsie
  if (!edge_visible()) return; const bool first = dim_ && edge_kind_ == 1; dim_ = edge_kind_ > 1 && !dim_; if (edge_kind_ == 1 && !first) return; if (full()) shade_.tint(shade_of(edge_color_, dim_));
  int g = edge_px(edge_kind_, s_); BYTE a = !dim_ ? 255 : strong_ ? 60 : edge_kind_ == 3 ? 90 : 130;
  for (int i = 0; i < 4; ++i) { bool hz = i < 2; Canvas c(hz ? mon_.w : g, hz ? g : mon_.h - 2 * g, 1, kFont); draw_edge(c, i, g, (edge_kind_ == 1 ? 3 : edge_kind_ == 2 ? 7 : 12) * s_, edge_color_); POINT at{i == 3 ? mon_.x + mon_.w - g : mon_.x, i == 1 ? mon_.y + mon_.h - g : hz ? mon_.y : mon_.y + g}; edge_[i].present(c, at, a); }
}
std::optional<LRESULT> AlarmWindow::msg(HWND h, UINT m, WPARAM, LPARAM l) {
  const bool big = h == full_.hwnd(); auto hit = [&] { float k = big ? fs_ : s_, x = GET_X_LPARAM(l) / k, y = GET_Y_LPARAM(l) / k; auto b = big ? full_buttons(cur_) : alarm_buttons(cur_); for (size_t i = 0; i < b.size() && i < cur_.buttons.size(); ++i) if (x >= b[i].x && y >= b[i].y && x < b[i].x + b[i].w && y < b[i].y + b[i].h) return int(i); return -1; };
  switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_MOUSEMOVE: SetCursor(LoadCursorW(nullptr, hit() >= 0 ? IDC_HAND : IDC_ARROW)); return 0;
    case WM_SETCURSOR: return TRUE;
    case WM_LBUTTONUP: if (int i = hit(); i >= 0) on_({cur_.buttons[i].cmd}); return 0;
    case WM_HOTKEY: on_({Command::Snooze}); return 0;
    case WM_CLOSE: return 0;  // se închide din butoane, nu din greșeală
  }
  return {};
}
