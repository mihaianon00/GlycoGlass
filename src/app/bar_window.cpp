// SPDX-License-Identifier: GPL-3.0-only
#include "app/bar_window.h"
#include "core/season.h"
#include "app/christmas.h"
#include "app/ring_view.h"
#include "app/hud_view.h"
#include "app/icon_store.h"
#include "app/play_pieces.h"
#include "app/top_bar.h"
#include "ui/drop.h"
#include <windowsx.h>
#include <algorithm>
#include <cmath>
static constexpr UINT_PTR kTick = 1, kLeave = 2, kHover = 3, kIntro = 4, kTrim = 5, kPull = 6, kWatch = 7;
BarWindow::~BarWindow() { stop_drops(w_.hwnd()); }
static bool in(RectI r, POINT p) { return p.x >= r.x && p.x < r.x + r.w && p.y >= r.y && p.y < r.y + r.h; }
// Fereastra are loc în plus spre mijlocul ecranului, pentru iconițele mărite. box: unde începe bara în ea.
Pt BarWindow::box() const { float a = (org_ - (tall(side_) ? win_.y : win_.x)) / s_, c = side_ == BarSide::Bottom || side_ == BarSide::Right ? kRoom : 2; return tall(side_) ? Pt{c, a} : Pt{a, c}; }
float BarWindow::along(float x, float y) const { auto b = box(); return tall(side_) ? y - b.y : x - b.x; }
float BarWindow::cross(float x, float y) const { auto b = box(); float v = tall(side_) ? x - b.x : y - b.y; return side_ == BarSide::Top || side_ == BarSide::Left ? kBarH - v : v; }  // 0..kBarH pe bară; negativ spre mijlocul ecranului
RectI BarWindow::px(RectF r) const { auto q = on_side(side_, r); auto b = box(); auto n = [&](float v) { return int(std::lround(v * s_)); }; return {n(q.x + b.x), n(q.y + b.y), n(q.w), n(q.h)}; }
RectI BarWindow::rect() const { auto b = box(); int d = int(kBarH * s_); return tall(side_) ? RectI{win_.x + int(b.x * s_), win_.y, d, win_.h} : RectI{win_.x, win_.y + int(b.y * s_), win_.w, d}; }
bool BarWindow::by_bar(POINT p) const { auto r = rect(); switch (side_) { case BarSide::Bottom: r.h = mon_.y + mon_.h + 1 - r.y; break; case BarSide::Top: r.h += r.y - mon_.y; r.y = mon_.y; break; case BarSide::Left: r.w += r.x - mon_.x; r.x = mon_.x; break; case BarSide::Right: r.w = mon_.x + mon_.w + 1 - r.x; break; } return in(r, p); }  // și fâșia dintre bară și marginea ecranului
RectI BarWindow::item_under(POINT p) const { for (auto* v : {&out_.left, &out_.right, &out_.icons}) for (auto& r : *v) if (r.w > 0) { auto q = px(r); q.x += win_.x; q.y += win_.y; if (in(q, p)) return q; } return {}; }
RectI BarWindow::cell_rect(CellKind k) const { for (size_t i = 0; i < plan_.cells.size() && i < out_.icons.size(); ++i) if (plan_.cells[i].kind == k) { auto q = px(out_.icons[i]); q.x += win_.x; q.y += win_.y; return q; } return {}; }
POINT BarWindow::inner(POINT p, float away) const { auto r = rect(); LONG d = LONG(away * s_); switch (side_) { case BarSide::Bottom: return {p.x, r.y - d}; case BarSide::Top: return {p.x, r.y + r.h + d}; case BarSide::Left: return {r.x + r.w + d, p.y}; default: return {r.x - d, p.y}; } }
int insert_slot(const std::vector<float>& m, float at) { int k = 0; for (float x : m) k += at > x; return k; }
void place_pin(std::vector<Pin>& v, Pin p, int at) { for (size_t i = 0; i < v.size(); ++i) if (v[i].target == p.target) { v.erase(v.begin() + ptrdiff_t(i)); if (at > int(i)) --at; break; } if (v.size() < 60) v.insert(v.begin() + std::clamp(at, 0, int(v.size())), std::move(p)); }
int BarWindow::slot_at(POINT p) const { if (!shown() || !(in({win_.x, win_.y, win_.w, win_.h}, p) || by_bar(p))) return -1; std::vector<float> m; std::vector<int> which; for (size_t i = 0; i < plan_.cells.size() && i < out_.icons.size(); ++i) if (auto& c = plan_.cells[i]; c.kind == CellKind::App && apps_[size_t(c.app)].pinned) { m.push_back(out_.icons[i].x + out_.icons[i].w / 2); which.push_back(c.app); } int k = insert_slot(m, along((p.x - win_.x) / s_, (p.y - win_.y) / s_)); return size_t(k) < which.size() ? which[size_t(k)] : which.empty() ? 0 : which.back() + 1; }  // locul printre toate cele fixate, și când unele stau în sertar
void BarWindow::set(const Settings& s, bool tray_hidden) {
  bool look = !(s.bar == set_.bar) || s.notch.on != set_.notch.on || !(s.top == set_.top) || !(s.fx == set_.fx) || !(s.look == set_.look) || theme_of(s).id != theme_ || tray_hidden != tray_hidden_ || !w_.hwnd(); set_ = s; theme_ = theme_of(s).id; tray_hidden_ = tray_hidden; rules_.on = s.bar.on; rules_.hide = s.bar.hide; if (!live_.snap) live_.snap = &none_;
  if (!s.bar.on) { stop_drops(w_.hwnd()); w_.destroy(); edge_.destroy(); tip_.destroy(); pull(Drawer::None); glass_ = {}; slide_ = 0; ticking_ = other_ = said_ = over_ = rules_.intro = rules_.near_edge = false; away_ = 0; return; }  // ceasurile mor odată cu fereastra: ce așteptau ele se uită aici, altfel bara rămâne blocată la întoarcere
  if (!w_.hwnd()) {
    auto f = [this](HWND h, UINT m, WPARAM a, LPARAM b) { return msg(h, m, a, b); }; w_.create(L"Bara", WS_EX_TOPMOST | WS_EX_NOACTIVATE, {0, 0, 10, 10}, f); edge_.create(L"", WS_EX_TOPMOST | WS_EX_NOACTIVATE, {0, 0, 10, 2}, [this](HWND, UINT m, WPARAM, LPARAM) -> std::optional<LRESULT> { if (m == WM_MOUSEMOVE && !rules_.near_edge) { rules_.near_edge = true; decide(); } if (m == WM_MOUSEMOVE && w_.hwnd()) SetTimer(w_.hwnd(), kLeave, 400, nullptr); if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE; return {}; });
    accept_drops(w_.hwnd(), {[this](POINT p) { ScreenToClient(w_.hwnd(), &p); rules_.near_edge = true; mouse_ = along(p.x / s_, p.y / s_); over_ = true; decide(); step(); int c = cell_at(p.x / s_, p.y / s_); if (c < 0) return false; auto& k = plan_.cells[size_t(c)]; return k.kind != CellKind::App || !apps_[size_t(k.app)].target.starts_with(L"shell:"); }, [this] { over_ = false; SetTimer(w_.hwnd(), kLeave, 400, nullptr); step(); },
      [this](POINT p, std::vector<std::wstring> f) { ScreenToClient(w_.hwnd(), &p); int c = cell_at(p.x / s_, p.y / s_); if (c >= 0 && ev_.drop) ev_.drop(plan_.cells[size_t(c)].app, std::move(f)); }});
  }
  SetWindowDisplayAffinity(w_.hwnd(), s.bar.discreet ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE); if (look) { glass_ = {}; sig_.clear(); } plan(); decide(); if (slide_ > 0) draw();
}
void BarWindow::apps(std::vector<BarApp> a, const Icons* i) { apps_ = std::move(a); icons_ = i; if (down_ >= 0 || look_.drag >= 0) { down_ = look_.drag = -1; } plan(); if (bar_signature(plan_, apps_, live_, set_) != sig_ && slide_ > 0) draw(); if (open_ == Drawer::Apps) { if (plan_.more.empty()) pull(Drawer::None); else if (drawer_text() != pop_sig_) draw_drawer(); } }
void BarWindow::update(const Live& l) { live_ = l; if (!live_.snap) live_.snap = &none_; live_.hidden = set_.bar.discreet && !over_ && open_ == Drawer::None; if (!w_.hwnd()) return; auto old = plan_.in.left.size() * 100 + plan_.in.right.size(); plan(); (void)old; if (slide_ > 0 && bar_signature(plan_, apps_, live_, set_) != sig_) draw(); if (open_ == Drawer::Figures && drawer_text() != pop_sig_) draw_drawer(); }
void BarWindow::background_changed() { glass_ = {}; sig_.clear(); if (!w_.hwnd()) return; plan(); if (slide_ > 0) draw(); }
void BarWindow::hold(bool on) { if (on) pull(Drawer::None); rules_.held = on; if (!on && w_.hwnd()) SetTimer(w_.hwnd(), kLeave, 200, nullptr); decide(); }
void BarWindow::other(bool on) { if (!w_.hwnd() || other_ == on) return; other_ = on; if (on) { if (rules_.hide != BarHide::Never) rules_.near_edge = true; decide(); } else SetTimer(w_.hwnd(), kLeave, 150, nullptr); }
void BarWindow::around(bool c, bool f) { rules_.covered = c; rules_.full_screen = f; decide(); }
void BarWindow::intro() { if (!w_.hwnd()) return; rules_.intro = true; SetTimer(w_.hwnd(), kIntro, 5000, nullptr); decide(); }
void BarWindow::plan() {
  if (!w_.hwnd()) return; s_ = scale_at({0, 0}); mon_ = monitor_at({0, 0}); side_ = set_.bar.side; bool up = tall(side_); auto base = tray_hidden_ ? mon_ : work_area_at({0, 0}); if (up && set_.top.on && base.y == mon_.y) { int t = int((kTopH + 6) * s_); base.y += t; base.h -= t; }  // docul din margine începe sub bara de sus
  org_ = up ? base.y : 0; plan_ = plan_bar(set_, apps_, live_, (up ? base.h : mon_.w) / s_); auto z = look_.drag >= 0 ? 0 : plan_.in.zoom; plan_.in.zoom = z; auto rest = layout_bar(plan_.in); float grow = set_.bar.magnify ? rest.icon * 1.1f : 6;
  int from = up ? base.y : mon_.x, to = from + (up ? base.h : mon_.w), a = std::max(from, org_ + int((rest.x0 - grow) * s_)), n = std::max(8, std::min(to, org_ + int((rest.x1 + grow) * s_)) - a), deep = int((kRoom + kBarH + 2) * s_), far_ = int((kRoom + kBarH + kMargin) * s_), near_ = int((margin(set_) - 2) * s_);
  RectI w = side_ == BarSide::Bottom ? RectI{a, base.y + base.h - far_, n, deep} : side_ == BarSide::Top ? RectI{a, base.y + near_, n, deep} : side_ == BarSide::Left ? RectI{base.x + near_, a, deep, n} : RectI{base.x + base.w - far_, a, deep, n}; if (!(w == win_)) { win_ = w; glass_ = {}; sig_.clear(); }
}
void BarWindow::draw() {
  if (!w_.hwnd()) return; auto th = theme_of(set_); plan_.in.mouse = mouse_; auto o = layout_bar(plan_.in); auto strip = rect(); strip.x -= win_.x; strip.y -= win_.y; float rad = std::min(th.radius * .72f, kBarH / 2);
  if (glass_.empty()) { auto bg = wallpaper_crop({win_.x + strip.x, win_.y + strip.y, strip.w, strip.h}); auto st = readable(themed(glass_style(set_.bar.glass, rad, s_), th), bg, th.light); glass_ = Glass(std::move(bg), strip.w, strip.h, st); }
  std::vector<uint32_t> px_(size_t(win_.w) * win_.h); auto hold = overlap(px({o.x0, 0, o.x1 - o.x0, kBarH}), strip); for (int y = hold.y; y < hold.y + hold.h; ++y) std::fill_n(px_.begin() + ptrdiff_t(y) * win_.w + hold.x, hold.w, 0x01000000u);  // golurile dintre bucăți rămân ale barei
  std::vector<RectF> parts; if (set_.look.joined) parts.push_back({o.x0 - 5, 0, o.x1 - o.x0 + 10, kBarH}); else { for (auto* v : {&o.left, &o.right}) for (auto& r : *v) if (r.w > 0 && r.y == 0) parts.push_back({r.x, 0, r.w, kBarH}); if (o.tray.w > 0) parts.push_back(o.tray); }
  if (!th.wood) for (auto& f : parts) { auto r = px(f); glass_.draw(px_, win_.w, r.x, r.y, r.x - strip.x, r.y - strip.y, r.w, r.h, rad * s_); if (th.neon) cut_corners(px_, win_.w, r, int(kCut * s_)); }
  Canvas c(win_.w, win_.h, s_, th.font, px_.data()); px_ = {}; static const Icons empty; auto b = box(); if (th.wood) for (auto& f : parts) { auto r = on_side(side_, f); draw_wood_bar(c, {r.x + b.x, r.y + b.y, r.w, r.h}, 20); } if (th.neon) for (auto& f : parts) { auto r = on_side(side_, f); draw_frame(c, {r.x + b.x, r.y + b.y, r.w, r.h}, th); } if (th.falls > 1 && set_.fx.hats && !parts.empty()) { auto r = on_side(side_, {o.x0 - 5, 0, o.x1 - o.x0 + 10, kBarH}); draw_sprig(c, {r.x + b.x, r.y + b.y, r.w, r.h}, th); } if (th.winter && set_.fx.caps) { int k = 2; for (auto& f : parts) { auto r = on_side(side_, f); draw_cap(c, {r.x + b.x, r.y + b.y, r.w, r.h}, 7, k += 3); } }
  draw_bar(c, b, plan_, o, apps_, icons_ ? *icons_ : empty, live_, set_, th, look_); out_ = std::move(o); sig_ = bar_signature(plan_, apps_, live_, set_); int d = int((1 - slide_) * 22 * s_) * (side_ == BarSide::Top || side_ == BarSide::Left ? -1 : 1);
  w_.present(c, {win_.x + (tall(side_) ? d : 0), win_.y + (tall(side_) ? 0 : d)}, BYTE(slide_ * 255)); if (tall(side_) || tip_.hwnd()) tip();
}
void BarWindow::tip() {  // la bara în picioare numele nu încape în fereastra ei
  auto a = tall(side_) && look_.label > 0 && look_.drag < 0 && size_t(look_.hover) < out_.icons.size() ? cell_label(plan_, look_.hover, apps_, live_, set_) : L""; if (a.empty()) { tip_.destroy(); return; } auto th = theme_of(set_); Canvas m(8, 8, s_, th.font); float w = tip_width(m, a); SIZE z{LONG(w * s_), LONG(27 * s_)}; auto r = beside(side_, top_of(look_.hover), z, mon_, 0);
  if (!tip_.hwnd()) tip_.create(L"", WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, r, [](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> { return {}; }); Canvas c(r.w, r.h, s_, th.font); draw_tip(c, {0, 0, c.w(), c.h()}, a, th, look_.label); tip_.present(c, {r.x, r.y}); tip_.show(true);
}
void BarWindow::decide() {
  if (!w_.hwnd()) return; if (bool v = rules_.visible(); v != said_) { said_ = v; if (ev_.visible) ev_.visible(v); } bool edge = set_.bar.hide != BarHide::Never && !rules_.full_screen; if (edge) { int h = std::max(2, int(2 * s_)); auto a = tray_hidden_ ? mon_ : work_area_at({0, 0}); RectI e = tall(side_) ? RectI{side_ == BarSide::Left ? a.x : a.x + a.w - h, win_.y, h, std::max(8, win_.h)} : RectI{win_.x, side_ == BarSide::Top ? a.y : a.y + a.h - h, std::max(8, win_.w), h}; Canvas c(e.w, e.h, s_, L"Segoe UI"); c.fill({0, 0, c.w(), c.h()}, 0, 0x00000001); edge_.present(c, {e.x, e.y}); } edge_.show(edge);
  if (rules_.visible() ? slide_ < 1 : slide_ > 0) step(); if (rules_.near_edge || open_ != Drawer::None) SetTimer(w_.hwnd(), kWatch, 400, nullptr);
}
// Paznicul: Windows poate uita să ne spună că mouse-ul a plecat. Cât barele stau numai din cauza mouse-ului, ne uităm unde e el cu adevărat; dacă a plecat de o secundă, le lăsăm să se retragă. Un sertar deschis prin apăsare mai stă puțin.
void BarWindow::watch() {
  if (!w_.hwnd()) return; if (!rules_.near_edge && open_ == Drawer::None) { KillTimer(w_.hwnd(), kWatch); away_ = 0; return; } POINT p; GetCursorPos(&p); if (fake_) p = *fake_; auto m = mon_; m.h = int(48 * s_); bool here = by_bar(p) || in({win_.x, win_.y, win_.w, win_.h}, p) || (pop_.hwnd() && in(pop_rc_, p)) || (set_.top.on && set_.top.along && in(m, p)); if (here || rules_.held || down_ >= 0 || look_.drag >= 0) { away_ = 0; return; }
  auto t = GetTickCount64(); if (!away_) { away_ = t; return; } if (t - away_ < (open_ != Drawer::None ? 2500 : 800)) return; away_ = 0; over_ = other_ = in_pop_ = kept_ = false; look_.hover = look_.item = look_.press = -1; pull(Drawer::None); rules_.near_edge = false; decide(); step();
}
void BarWindow::step() { if (!ticking_ && w_.hwnd()) { ticking_ = true; SetTimer(w_.hwnd(), kTick, 15, nullptr); } }
void BarWindow::settle() {
  bool want = rules_.visible(); float was = slide_; slide_ = std::clamp(slide_ + (want ? .14f : -.12f), 0.f, 1.f); float z = plan_.in.zoom, to = over_ && set_.bar.magnify && look_.drag < 0 ? 1.f : 0.f; z = to > z ? std::min(to, z + .16f) : std::max(to, z - .16f); float lab = look_.hover >= 0 && over_ && !(rules_.held) ? std::min(1.f, look_.label + .2f) : 0; bool busy = slide_ != (want ? 1.f : 0.f) || z != to || (look_.hover >= 0 && over_ && !rules_.held && lab < 1);
  plan_.in.zoom = z; look_.label = lab; if (was == 0 && slide_ > 0) { plan(); w_.show(true); SetWindowPos(w_.hwnd(), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); } if (slide_ > 0) draw(); else if (was > 0) { w_.show(false); tip_.destroy(); pull(Drawer::None); over_ = false; look_ = {}; }
  if (!busy) { KillTimer(w_.hwnd(), kTick); ticking_ = false; SetTimer(w_.hwnd(), kTrim, 1500, nullptr); }
}
int BarWindow::cell_at(float x, float y) const { if (float d = cross(x, y); d < -30 || d > kBarH) return -1; float gx = along(x, y); if (gx < out_.tray.x || gx > out_.tray.x + out_.tray.w) return -1; int i = icon_at(out_, gx); return i >= 0 && size_t(i) < plan_.cells.size() ? i : -1; }
int BarWindow::item_at(float x, float y) const { if (float d = cross(x, y); d < 0 || d > kBarH) return -1; float gx = along(x, y), gy = cross(x, y); auto in = [&](const RectF& r) { return r.w > 0 && gx >= r.x && gx < r.x + r.w && gy >= r.y && gy <= r.y + r.h; }; for (size_t i = 0; i < out_.left.size(); ++i) if (in(out_.left[i])) return int(i); for (size_t i = 0; i < out_.right.size(); ++i) if (in(out_.right[i])) return int(100 + i); return -1; }
POINT BarWindow::top_of(int c, float away) const { auto& r = out_.icons[size_t(c)]; LONG m = org_ + LONG((r.x + r.w / 2) * s_); return inner({m, m}, away); }
int BarWindow::pin_slot(float gx) const { int best = -1; float d = 1e9f; for (size_t i = 0; i < plan_.cells.size() && i < out_.icons.size(); ++i) { auto& c = plan_.cells[i]; if (c.kind != CellKind::App || !apps_[size_t(c.app)].pinned) continue; float k = std::fabs(out_.icons[i].x + out_.icons[i].w / 2 - gx); if (k < d) { d = k; best = c.app; } } return best; }
std::optional<LRESULT> BarWindow::msg(HWND h, UINT m, WPARAM w, LPARAM l) {
  float x = GET_X_LPARAM(l) / s_, y = GET_Y_LPARAM(l) / s_; auto screen = [&] { POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &p); return p; };
  switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, IDC_ARROW)); return TRUE;
    case WM_TIMER:
      if (w == kTrim) { KillTimer(h, w); if (!ticking_) give_back_memory(); return 0; }
      if (w == kTick) settle();
      else if (w == kPull) { KillTimer(h, w); if (want_ != Drawer::None) { if (want_ != open_) pull(want_); } else if (!in_pop_ && !kept_) pull(Drawer::None); }
      else if (w == kWatch) { watch(); return 0; }
      else if (w == kIntro) { KillTimer(h, w); rules_.intro = false; decide(); }
      else if (w == kLeave) { KillTimer(h, w); if (other_ || open_ != Drawer::None) { SetTimer(h, kLeave, 250, nullptr); return 0; } POINT p; GetCursorPos(&p); if (fake_) p = *fake_; if (by_bar(p) && rules_.near_edge && !over_) SetTimer(h, kLeave, 250, nullptr); else if (!over_) { rules_.near_edge = false; decide(); } }
      else if (w == kHover) { KillTimer(h, w); if (look_.hover >= 0 && over_ && look_.drag < 0 && plan_.cells[size_t(look_.hover)].kind == CellKind::App) { told_ = plan_.cells[size_t(look_.hover)].app; if (ev_.hover) ev_.hover(told_, top_of(look_.hover)); } else if (told_ >= 0) { told_ = -1; if (ev_.hover) ev_.hover(-1, {}); } }
      return 0;
    case WM_MOUSELEAVE: over_ = false; want(Drawer::None); look_.hover = look_.item = look_.press = -1; if (rules_.hide != BarHide::Never) SetTimer(h, kLeave, kPatience, nullptr); SetTimer(h, kHover, 220, nullptr); if (set_.bar.discreet) { live_.hidden = true; } step(); return 0;
    case WM_MOUSEMOVE: {
      if (!over_) { over_ = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); if (rules_.hide != BarHide::Never) rules_.near_edge = true; live_.hidden = false; }
      mouse_ = along(x, y); POINT p = screen();
      if (down_ >= 0 && look_.drag < 0 && std::abs(p.x - from_.x) + std::abs(p.y - from_.y) > int(7 * s_)) { auto& c = plan_.cells[size_t(down_)]; if (c.kind == CellKind::App && apps_[size_t(c.app)].pinned) { look_.drag = down_; look_.press = -1; if (told_ >= 0 && ev_.hover) { told_ = -1; ev_.hover(-1, {}); } } else down_ = -1; }
      if (look_.drag >= 0) { look_.drag_x = mouse_; step(); return 0; }
      int c = cell_at(x, y), i = c < 0 ? item_at(x, y) : -1; if (c != look_.hover) { look_.hover = c; look_.label = 0; SetTimer(h, kHover, told_ >= 0 ? 90 : 380, nullptr); } look_.item = i; bool figure = i >= 0 && (i >= 100 ? plan_.right[size_t(i - 100)] : plan_.left[size_t(i)]) != BarItem::Music && i < 100; want(!set_.bar.spill || down_ >= 0 ? Drawer::None : c >= 0 && plan_.cells[size_t(c)].kind == CellKind::More ? Drawer::Apps : figure ? Drawer::Figures : Drawer::None); step(); return 0;
    }
    case WM_LBUTTONDOWN: down_ = cell_at(x, y); down_item_ = down_ < 0 ? item_at(x, y) : -1; from_ = screen(); look_.press = down_; SetCapture(h); step(); return 0;
    case WM_LBUTTONUP: {
      int d = down_, di = down_item_, g = look_.drag; down_ = down_item_ = look_.drag = look_.press = -1; if (GetCapture() == h) ReleaseCapture(); step();
      if (g >= 0) { int from = plan_.cells[size_t(g)].app; if (cross(x, y) < -34) { if (ev_.unpin) ev_.unpin(from); } else if (int to = pin_slot(along(x, y)); to >= 0 && to != from && ev_.reorder) ev_.reorder(from, to); return 0; }
      if (d >= 0 && cell_at(x, y) == d && plan_.cells[size_t(d)].kind == CellKind::More) { if (open_ == Drawer::Apps && kept_) pull(Drawer::None); else { pull(Drawer::Apps); kept_ = true; } return 0; } if (d >= 0 || di >= 0) pull(Drawer::None);
      if (d >= 0 && cell_at(x, y) == d && ev_.click) ev_.click(plan_.cells[size_t(d)], GetKeyState(VK_SHIFT) < 0); else if (di >= 0 && item_at(x, y) == di && ev_.item) { bool right = di >= 100; auto k = size_t(di % 100); auto it = right ? plan_.right[k] : plan_.left[k]; float rx = along(x, y) - (right ? out_.right[k].x : out_.left[k].x); int part = tall(side_) ? rx < 51 ? -1 : std::clamp(int((x - box().x - 5) / 18), 0, 2) : rx < 60 ? -1 : std::clamp(int((rx - 60) / 27), 0, 2); ev_.item(it, it == BarItem::Music ? part : 0); }
      return 0;
    }
    case WM_CAPTURECHANGED: if (HWND(l) != h && (down_ >= 0 || look_.drag >= 0)) { down_ = down_item_ = look_.drag = look_.press = -1; step(); } return 0;
    case WM_MBUTTONUP: if (int c = cell_at(x, y); c >= 0 && plan_.cells[size_t(c)].kind != CellKind::More && ev_.click) ev_.click(plan_.cells[size_t(c)], true); return 0;
    case WM_RBUTTONUP: { int c = cell_at(x, y); POINT p = inner(screen(), 6); if (told_ >= 0 && ev_.hover) { told_ = -1; ev_.hover(-1, {}); } if (c >= 0 && plan_.cells[size_t(c)].kind != CellKind::More) { p = top_of(c, 6); if (ev_.cell_menu) ev_.cell_menu(plan_.cells[size_t(c)], p); } else if (ev_.bar_menu) ev_.bar_menu(p); return 0; }
    case WM_CLOSE: return 0;
  }
  return {};
}
// Sertarul: se ridică la mouse, stă cât mouse-ul e pe bară sau pe el; apăsat pe „+N”, rămâne până la a doua apăsare
void BarWindow::want(Drawer d) { if (d == want_) return; want_ = d; if (w_.hwnd()) SetTimer(w_.hwnd(), kPull, d == Drawer::None ? 300 : open_ != Drawer::None ? 110 : 260, nullptr); }
std::wstring BarWindow::drawer_text() const { std::wstring r; if (open_ == Drawer::Figures) for (auto i : all_figures(plan_, live_, set_)) r += std::to_wstring(int(i)) + L":" + figure_text(i, live_, set_) + L"|"; else for (int i : plan_.more) if (size_t(i) < apps_.size()) r += apps_[size_t(i)].target + std::to_wstring(apps_[size_t(i)].badge) + L"|"; return r + std::to_wstring(pop_hot_); }
POINT BarWindow::drawer_from() const {
  float a = 0, z = 0; if (open_ == Drawer::Apps) { for (size_t i = 0; i < plan_.cells.size() && i < out_.icons.size(); ++i) if (plan_.cells[i].kind == CellKind::More) { a = out_.icons[i].x; z = a + out_.icons[i].w; } } else for (auto& r : out_.left) if (r.w > 0) { if (z == 0) a = r.x; z = r.x + r.w; } LONG m = org_ + LONG((a + z) / 2 * s_); return inner({m, m}, 0); }
void BarWindow::pull(Drawer d) {
  if (d == Drawer::None || d != open_) kept_ = false; if (d == open_ && d != Drawer::None) return; if (told_ >= 0 && d != Drawer::None && ev_.hover) { told_ = -1; ev_.hover(-1, {}); } open_ = d; pop_hot_ = pop_down_ = -1; in_pop_ = false; if (d == Drawer::None) { want_ = d; pop_bg_ = {}; if (pop_.hwnd()) { pop_.destroy(); if (w_.hwnd()) SetTimer(w_.hwnd(), kLeave, 150, nullptr); } return; } draw_drawer(); if (w_.hwnd()) SetTimer(w_.hwnd(), kWatch, 700, nullptr);
}
void BarWindow::draw_drawer() {
  pop_items_ = open_ == Drawer::Figures ? all_figures(plan_, live_, set_) : std::vector<BarItem>{}; pop_apps_ = open_ == Drawer::Apps ? plan_.more : std::vector<int>{}; int n = int(pop_items_.size() + pop_apps_.size()); if (!n || !shown()) { pull(Drawer::None); return; } bool fig = open_ == Drawer::Figures; int per = fig ? std::min(n, n == 4 ? 2 : n > 6 ? 4 : 3) : std::min(n, 9); float cw = fig ? 128.f : 86.f, ch = fig ? kBarH : 80.f, pad = 12, gap = fig ? 6.f : 4.f; pop_at_ = card_grid(n, per, cw, ch, pad, gap); int rows = (n + per - 1) / per; auto th = theme_of(set_);
  SIZE z{LONG((2 * pad + float(per) * cw + float(per - 1) * gap) * s_), LONG((2 * pad + float(rows) * ch + float(rows - 1) * gap + (th.wood ? 6 : 0)) * s_)}; pop_rc_ = beside(side_, drawer_from(), z, mon_, int(9 * s_)); float rad = std::min(th.radius, 24.f); if (pop_bg_.empty() || !(pop_bg_rc_ == pop_rc_) || pop_bg_theme_ != th.id) { pop_bg_ = th.wood ? wood_board(pop_rc_.w, pop_rc_.h, s_, th, rad) : panel_glass(pop_rc_, th.neon ? th.radius : rad, th, s_); pop_bg_rc_ = pop_rc_; pop_bg_theme_ = th.id; } Canvas c(pop_rc_.w, pop_rc_.h, s_, th.font, pop_bg_.data()); if (th.neon) draw_frame(c, {0, 0, c.w(), c.h()}, th); static const Icons empty; auto l = live_; l.hidden = false;
  if (fig) draw_figure_cards(c, pop_items_, pop_at_, l, set_, th, pop_hot_); else draw_app_cards(c, pop_apps_, pop_at_, apps_, icons_ ? *icons_ : empty, l, set_, th, pop_hot_); if (!pop_.hwnd()) pop_.create(L"Sertar", WS_EX_TOPMOST | WS_EX_NOACTIVATE, pop_rc_, [this](HWND h, UINT m, WPARAM a, LPARAM b) { return drawer_msg(h, m, a, b); }); SetWindowDisplayAffinity(pop_.hwnd(), set_.bar.discreet ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE); pop_.present(c, {pop_rc_.x, pop_rc_.y}); pop_.show(true); pop_sig_ = drawer_text();
}
std::optional<LRESULT> BarWindow::drawer_msg(HWND h, UINT m, WPARAM, LPARAM l) {
  auto at = [&] { float x = GET_X_LPARAM(l) / s_, y = GET_Y_LPARAM(l) / s_; for (size_t i = 0; i < pop_at_.size(); ++i) { auto& r = pop_at_[i]; if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return int(i); } return -1; };
  switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_CLOSE: return 0; case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, pop_hot_ >= 0 ? IDC_HAND : IDC_ARROW)); return TRUE;
    case WM_MOUSEMOVE: { if (!in_pop_) { in_pop_ = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); } if (int k = at(); k != pop_hot_) { pop_hot_ = k; draw_drawer(); } return 0; }
    case WM_MOUSELEAVE: in_pop_ = false; pop_hot_ = pop_down_ = -1; draw_drawer(); if (w_.hwnd()) SetTimer(w_.hwnd(), kPull, 420, nullptr); return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: pop_down_ = at(); return 0;
    case WM_LBUTTONUP: case WM_MBUTTONUP: { int k = at(); bool mid = m == WM_MBUTTONUP, same = k >= 0 && (mid || k == pop_down_); pop_down_ = -1; if (!same) return 0; if (open_ == Drawer::Apps) { Cell c{CellKind::App, pop_apps_[size_t(k)]}; pull(Drawer::None); if (ev_.click) ev_.click(c, mid || GetKeyState(VK_SHIFT) < 0); } else if (!mid) { auto i = pop_items_[size_t(k)]; pull(Drawer::None); if (ev_.item) ev_.item(i, i == BarItem::Music ? 1 : 0); } return 0; }
    case WM_RBUTTONUP: { int k = at(); if (k >= 0 && open_ == Drawer::Apps && ev_.cell_menu) { Cell c{CellKind::App, pop_apps_[size_t(k)]}; POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &p); pull(Drawer::None); ev_.cell_menu(c, p); } return 0; }
  }
  return {};
}
