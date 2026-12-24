// SPDX-License-Identifier: GPL-3.0-only
#include "app/widget_window.h"
#include "app/desktop_watch.h"
#include "core/season.h"
#include "app/christmas.h"
#include "app/glass.h"
#include "app/ring_view.h"
#include "app/play_pieces.h"
#include "app/space_pieces.h"
#include "core/strings_ro.h"
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <format>
#include <utility>
static constexpr UINT_PTR kSpin = 21; static constexpr uint32_t kMint = 0x86B6FFFF;
RectI WidgetWindow::px() const { int p = pad(); return {int((wd_.rc.x - p) * s_), int((wd_.rc.y - top()) * s_), int((wd_.rc.w + 2 * p) * s_), int((wd_.rc.h + p + top()) * s_)}; }
float WidgetWindow::tilt() const { return editing_ || cap_ ? 0 : space_tilt(wd_, theme_of(set_)); }
void WidgetWindow::song(bool on, int part) { if (on == playing_ && part == song_) return; playing_ = on; song_ = part; if (alive() && find_piece(wd_, PieceKind::MusicBox) >= 0) draw(); }
void WidgetWindow::state(const Live& l) { live_ = &l; if (alive() && (wants(PieceKind::System) || wants(PieceKind::Notes) || wants(PieceKind::Hud) || std::any_of(wd_.pieces.begin(), wd_.pieces.end(), [](auto& p) { return play_piece(p.kind); })) && signature() != sig_) draw(); }
Look WidgetWindow::look() const { static const SysInfo none; Look l{wd_.discreet && !hover_ && !editing_, lost_, playing_, song_}; l.sys = live_ ? &live_->sys : &none; l.notes = live_ ? live_->notices.get() : nullptr; l.live = live_; l.raised = lift_; l.ornament = !parts_ || !parts_->ok(); return l; }
// HUD-ul: cununa și butonul de sub mouse stau în ferestre alăturate
RectF WidgetWindow::hud_rect() const { int i = find_piece(wd_, PieceKind::Hud); return i < 0 ? RectF{} : piece_rect(i); }
RectI WidgetWindow::core() const { auto f = hud_fit(hud_rect()); Pt m = f.to(kHudMid); float r = 190 * f.k; return {int((wd_.rc.x + m.x - r) * s_), int((wd_.rc.y + m.y - r) * s_), int(2 * r * s_), int(2 * r * s_)}; }
void WidgetWindow::hud_place() { if (!wants(PieceKind::Hud)) { parts_.reset(); return; } if (!parts_) parts_ = std::make_unique<HudParts>(); auto f = hud_fit(hud_rect()); Pt m = f.to(kHudMid); parts_->place(w_.hwnd(), {(wd_.rc.x + m.x) * s_, (wd_.rc.y + m.y) * s_}, f.k * s_, theme_of(set_)); }
void WidgetWindow::hud_over(int slot) {
  if (!parts_) return; bool button = slot >= 0 && slot < int(kHudSlots) && !moving_; if (slot != over_) { over_ = slot; auto f = hud_fit(hud_rect()); if (button) { auto v = hud_items(set_, snap_, look(), now_); Pt p = f.to(hud_spot(size_t(slot))); parts_->hover(w_.hwnd(), {(wd_.rc.x + p.x) * s_, (wd_.rc.y + p.y) * s_}, f.k * s_, size_t(slot), &v[size_t(slot)], theme_of(set_)); } else parts_->hover(w_.hwnd(), {}, 1, 0, nullptr, theme_of(set_)); }
  BOOL lively = TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &lively, 0); if (set_.hud.spin && lively && (hover_ || lift_)) { if (!spun_) { spun_ = GetTickCount64(); SetTimer(w_.hwnd(), kSpin, 40, nullptr); } } else { KillTimer(w_.hwnd(), kSpin); spun_ = 0; }
}
void WidgetWindow::lift(bool on) { if (lift_ == on || !alive()) return; lift_ = on; draw(); place(); hud_over(over_); }
void WidgetWindow::set(const Widget& w, const Settings& set, bool editing, bool selected, int piece) {
  bool affinity = !alive() || w.discreet != wd_.discreet, z = !alive() || w.on_top != wd_.on_top || editing != editing_; wd_ = w; set_ = set; editing_ = editing; selected_ = selected; piece_ = piece; s_ = scale_at({0, 0}); cap_ = theme_of(set_).winter && set_.fx.caps;
  if (!alive()) w_.create(ro::kTitle, WS_EX_NOACTIVATE, px(), [this](HWND h, UINT m, WPARAM a, LPARAM b) { return msg(h, m, a, b); });
  if (affinity) SetWindowDisplayAffinity(w_.hwnd(), wd_.discreet ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE);
  hud_place(); draw(); if (z) place(); w_.show(true); if (parts_) parts_->level(w_.hwnd());
}
void WidgetWindow::place() {
  if (!alive()) return; bool top = wd_.on_top || editing_ || lift_; struct After { WidgetWindow* w; ~After() { if (w->parts_) w->parts_->level(w->w_.hwnd()); } } after{this};
  if (!top) {  // „Arată desktopul” pune desktopul peste noi; atunci ne ridicăm, altfel stăm sub toate ferestrele
    raised_ = under_desktop(w_.hwnd());
  }
  constexpr UINT f = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE; if (top || raised_) { if (!(GetWindowLongW(w_.hwnd(), GWL_EXSTYLE) & WS_EX_TOPMOST)) SetWindowPos(w_.hwnd(), HWND_TOPMOST, 0, 0, 0, 0, f); return; }  // deja sus: nu trecem peste graficul, meniul sau alarma deschise între timp
  SetWindowPos(w_.hwnd(), HWND_NOTOPMOST, 0, 0, 0, 0, f); SetWindowPos(w_.hwnd(), HWND_BOTTOM, 0, 0, 0, 0, f);
}
std::wstring WidgetWindow::signature() const {
  auto l = look(); std::wstring s = banner_text(wd_, snap_, set_, l); for (auto& p : wd_.pieces) { auto t = piece_text(p.kind, snap_, set_, now_); s += L"|" + t.main + (t.struck ? L"x" : L"") + t.label + t.extra; if (p.kind == PieceKind::Graph) s += std::to_wstring(snap_.last24h.empty() ? 0 : snap_.last24h.back().t_ms) + L"/" + std::to_wstring(snap_.last24h.size()) + L"/" + std::to_wstring(now_ / (2 * kMinute)); if (p.kind == PieceKind::System) { auto& y = *l.sys; s += std::format(L"{}/{}/{}/{}/{}/{}", y.cpu / 4, y.mem / 2, y.battery, y.charging, y.volume, y.muted); } if (p.kind == PieceKind::Notes && l.notes) for (size_t i = 0; i < l.notes->size() && i < 6; ++i) s += std::to_wstring((*l.notes)[i].id) + L","; if (play_piece(p.kind)) s += play_signature(p.kind, snap_, set_, l, now_); if (p.kind == PieceKind::Hud) s += std::format(L"{}{}", l.live ? l.live->desk : -1, l.live && l.live->desk_open); if (p.kind == PieceKind::Hud) for (auto& h : hud_items(set_, snap_, l, now_)) s += h.name + h.sub + std::format(L"{}/{}/{};", int(h.part * 40), h.count, h.alert); if (p.kind == PieceKind::Ring || p.kind == PieceKind::Hud) { auto g = glance(snap_, set_, theme_of(set_), lost_, l.hidden, now_); s += g.delta + g.age + g.warn + std::to_wstring(g.trend) + std::to_wstring(snap_.predict.value_or(0)); } if (p.kind == PieceKind::Value && !snap_.last24h.empty()) s += std::to_wstring(int(snap_.last24h.back().trend)); }
  return s + (l.hidden ? L"h" : L"") + (l.raised ? L"r" : L"") + (l.ornament ? L"o" : L"");
}
void WidgetWindow::update(const Snapshot& s, bool lost, int64_t now) { snap_ = s; lost_ = lost; now_ = now; if (signature() != sig_) draw(); }
RectF WidgetWindow::piece_rect(int i) const { auto a = content_area(wd_, find_piece(wd_, PieceKind::Hud) < 0 && !banner_text(wd_, snap_, set_, {false, lost_}).empty()); auto& r = wd_.pieces[i].rc; return {a.x + r.x * a.w, a.y + r.y * a.h, r.w * a.w, r.h * a.h}; }
void WidgetWindow::draw() {
  if (!alive()) return; auto th = theme_of(set_); int gw = int(wd_.rc.w * s_), gh = int(wd_.rc.h * s_), p = int(pad() * s_); RectI g{int(wd_.rc.x * s_), int(wd_.rc.y * s_), gw, gh}; float rad = wd_.corner < 0 ? th.radius : float(wd_.corner);
  auto l = look(); bool hud = wants(PieceKind::Hud); bool bare = wd_.glass == "fara"; sig_ = signature(); auto w = px(); Canvas c(w.w, w.h, s_, th.font); float o = p / s_, v = float(int(top() * s_)) / s_;
  auto inner = [&](Canvas& k) { draw_widget(k, wd_, snap_, set_, th, l, now_); };
  if (dragging_) c.fill({o, v, float(wd_.rc.w), float(wd_.rc.h)}, rad, 0x0E1E30D0);
  else if ((glass_.empty() && !bare) || !(glass_rc_ == g) || glass_kind_ != wd_.glass || glass_corner_ != wd_.corner || glass_theme_ != th.id) { glass_ = {}; if (wd_.glass == "lemn") glass_ = wood_board(gw, gh, s_, th, rad); else if (!bare) { auto bg = wallpaper_crop(g); glass_ = make_glass(bg, gw, gh, readable(themed(glass_style(wd_.glass, rad, s_), th), bg, th.light)); if (th.neon) cut_corners(glass_, gw, {0, 0, gw, gh}, int(kCut * s_)); } glass_rc_ = g; glass_theme_ = th.id; glass_kind_ = wd_.glass; glass_corner_ = wd_.corner; }
  if (hud && bare && !dragging_) { c.push({o, v}); if (editing_) c.fill({0, 0, float(wd_.rc.w), float(wd_.rc.h)}, 0, 0x00000002); inner(c); c.pop(); } else {
  Canvas in(gw, gh, s_, th.font, dragging_ || bare ? nullptr : glass_.data()); if (bare) in.fill({0, 0, in.w(), in.h()}, 0, 0x00000002);  // aproape nevăzut, ca să se poată apăsa oriunde
  if (th.id == "spatial" && !bare && !dragging_ && wd_.glass != "lemn") draw_sheen(in, {0, 0, in.w(), in.h()}, rad); if (th.neon && !bare && !dragging_ && wd_.glass != "lemn") draw_frame(in, {0, 0, in.w(), in.h()}, th); inner(in); c.image(in, {o, v}); }
  if (cap_ && !hud) { float down = 12; auto a = content_area(wd_, false); for (auto& q : wd_.pieces) down = std::min(down, q.rc.y * a.h - 1); draw_cap(c, {o, v, float(wd_.rc.w), float(wd_.rc.h)}, std::max(3.f, down), int(i_) * 3 + 3); }  // coboară numai până deasupra textului
  if (editing_) {
    float W = float(wd_.rc.w), H = float(wd_.rc.h); c.stroke({o, o, W, H}, rad, selected_ ? kMint : 0xFFFFFF66, selected_ ? 2.f : 1.2f);
    for (int i = 0; i < int(wd_.pieces.size()); ++i) { auto r = piece_rect(i); r.x += o; r.y += o; bool on = selected_ && i == piece_; c.stroke(r, 12, on ? kMint : 0xFFFFFF77, on ? 2.f : 1.1f, !on); if (!selected_) continue; Pt x{r.x + r.w - 2, r.y + 4}; c.circle(x, 9, 0xFFFFFFFF); c.line({x.x - 3.5f, x.y - 3.5f}, {x.x + 3.5f, x.y + 3.5f}, 0x0B0E14FF, 1.5f); c.line({x.x + 3.5f, x.y - 3.5f}, {x.x - 3.5f, x.y + 3.5f}, 0x0B0E14FF, 1.5f); if (on) { c.circle({r.x + r.w - 3, r.y + r.h - 3}, 6, kMint); } }
    if (selected_) for (int k = 0; k < 8; ++k) { float hx[] = {0, .5f, 1, 1, 1, .5f, 0, 0}, hy[] = {0, 0, 0, .5f, 1, 1, 1, .5f}; Pt q{o + hx[k] * W, o + hy[k] * H}; c.circle(q, 8, 0x0B1624FF); c.ring(q, 7.5f, kMint, 1.4f); c.circle(q, 4.5f, kMint); }
    if (dragging_) { auto t = std::to_wstring(wd_.rc.w) + L" × " + std::to_wstring(wd_.rc.h); RectF b{o + W / 2 - 54, o + H - 40, 108, 28}; c.fill(b, 12, kMint); c.text(t, b, {14, 0x06201CFF, 700, Align::Center}); }
  }
  if (parts_) hud_place(); if (int s0 = std::exchange(over_, -1); parts_ && s0 >= 0) hud_over(s0);
  auto seen = BYTE(std::clamp(editing_ ? std::max(.6f, wd_.opacity) : wd_.opacity, .2f, 1.f) * 255); if (float q = tilt()) { auto v2 = c.pixels(); tilt_pixels(v2, w.w, w.h, q); Canvas z(w.w, w.h, s_, th.font, v2.data()); w_.present(z, {w.x, w.y}, seen); return; } w_.present(c, {w.x, w.y}, seen);
}
WidgetWindow::Hit WidgetWindow::hit(float x, float y) const {
  float W = float(wd_.rc.w), H = float(wd_.rc.h); auto close = [&](float a, float b, float r) { return (x - a) * (x - a) + (y - b) * (y - b) <= r * r; };
  if (selected_) { for (int i = int(wd_.pieces.size()); i-- > 0;) { auto r = piece_rect(i); if (close(r.x + r.w - 2, r.y + 4, 11)) return {Hit::Remove, i}; } float hx[] = {0, .5f, 1, 1, 1, .5f, 0, 0}, hy[] = {0, 0, 0, .5f, 1, 1, 1, .5f}; for (int k = 0; k < 8; ++k) if (close(hx[k] * W, hy[k] * H, 15)) return {Hit::Handle, k}; if (piece_ >= 0 && piece_ < int(wd_.pieces.size())) { auto r = piece_rect(piece_); if (close(r.x + r.w - 3, r.y + r.h - 3, 13)) return {Hit::Corner, piece_}; } }
  for (int i = int(wd_.pieces.size()); i-- > 0;) { auto r = piece_rect(i); if (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) return {Hit::PieceBody, i}; }
  return {Hit::Body, 0};
}
void WidgetWindow::drop() {
  if (drag_.k == Hit::None) return; bool m = moving_; drag_ = {}; moving_ = false; if (GetCapture() == w_.hwnd()) ReleaseCapture(); if (!m) return;
  wd_.rc = move_by(wd_.rc, 0, 0, GetKeyState(VK_MENU) < 0 ? 0 : 16); if (ev_->moved) ev_->moved(i_, wd_.rc);
}
std::optional<LRESULT> WidgetWindow::msg(HWND h, UINT m, WPARAM w, LPARAM l) {
  float x = GET_X_LPARAM(l) / s_ - pad(), y = GET_Y_LPARAM(l) / s_ - top(); if (float q = tilt()) { float h2 = float(wd_.rc.h) / 2; y = h2 + (y - h2) / tilt_scale(std::clamp(x / float(wd_.rc.w), 0.f, 1.f), q); }  // panoul înclinat: apăsarea cade pe ce se vede
  auto at = [&] { POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &p); return p; };
  switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_WINDOWPOSCHANGING: if (!wd_.on_top && !editing_ && !raised_ && !lift_) { auto* p = reinterpret_cast<WINDOWPOS*>(l); if (!(p->flags & SWP_NOZORDER) && p->hwndInsertAfter != HWND_NOTOPMOST) p->hwndInsertAfter = HWND_BOTTOM; } return 0;
    case WM_RBUTTONUP: { POINT p; GetCursorPos(&p); ev_->menu(i_, p); return 0; }
    case WM_TIMER: if (w == kSpin && parts_) { auto t = GetTickCount64(); parts_->tick(std::min(.2f, float(t - spun_) / 1000)); spun_ = t; return 0; } return {};
    case WM_LBUTTONDBLCLK: if (editing_) return 0; if (wants(PieceKind::Hud)) { down_ = true; return 0; } if (auto q = hit(x, y); q.k == Hit::PieceBody && (wd_.pieces[size_t(q.i)].kind == PieceKind::MusicBox || play_button(wd_.pieces[size_t(q.i)].kind))) { down_ = true; return 0; } ev_->open(i_); return 0;
    case WM_MOUSELEAVE: hover_ = false; if (wd_.discreet) draw(); hud_over(-1); return 0;
    case WM_SETCURSOR: return TRUE;
    case WM_LBUTTONDOWN: {
      if (!editing_) { down_ = true; if (wd_.locked) return 0; drag_ = {Hit::Body, 0}; from_ = at(); rc0_ = wd_.rc; SetCapture(h); return 0; } drag_ = hit(x, y); if (drag_.k == Hit::Remove) { auto i = drag_.i; drag_ = {}; ev_->remove(i_, i); return 0; }
      auto d = drag_; ev_->select(i_, d.k == Hit::PieceBody || d.k == Hit::Corner ? d.i : d.k == Hit::Handle ? piece_ : -1); drag_ = d; from_ = at(); rc0_ = wd_.rc; if (d.k == Hit::PieceBody || d.k == Hit::Corner) pc0_ = wd_.pieces[d.i].rc; SetCapture(h); return 0;
    }
    case WM_MOUSEMOVE: {
      if (!hover_) { hover_ = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); if (wd_.discreet) draw(); }
      if (!editing_) {  // tragere directă: fereastra urmează mouse-ul, iar așezarea pe grilă și sticla nouă vin la eliberare
        int over = parts_ && !moving_ ? hud_hit(hud_rect(), x, y, hud_items(set_, snap_, look(), now_), hud_foot(set_, lift_)) : -1; if (parts_) hud_over(over); bool press = false; if (!parts_ && !moving_) if (auto q = hit(x, y); q.k == Hit::PieceBody) { auto r = piece_rect(q.i); press = play_hit(wd_.pieces[size_t(q.i)].kind, r.w, r.h, x - r.x, y - r.y) >= 0; } SetCursor(LoadCursorW(nullptr, moving_ ? IDC_SIZEALL : over >= 0 || press ? IDC_HAND : IDC_ARROW)); if (drag_.k != Hit::Body) return 0; if (!(w & MK_LBUTTON)) { drop(); return 0; } POINT p = at(); int dx = int(std::lround((p.x - from_.x) / s_)), dy = int(std::lround((p.y - from_.y) / s_)); if (!moving_ && std::abs(dx) + std::abs(dy) < 4) return 0; moving_ = true;
        wd_.rc = move_by(rc0_, dx, dy, 0); auto q = px(); SetWindowPos(h, nullptr, q.x, q.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); if (parts_) hud_place(); return 0;
      }
      if (drag_.k == Hit::None) { auto q = hit(x, y); LPCWSTR sizes[] = {IDC_SIZENWSE, IDC_SIZENS, IDC_SIZENESW, IDC_SIZEWE}; SetCursor(LoadCursorW(nullptr, q.k == Hit::Handle ? sizes[q.i % 4] : q.k == Hit::Remove ? IDC_HAND : q.k == Hit::Corner ? IDC_SIZENWSE : IDC_SIZEALL)); return 0; }
      POINT p = at(); int dx = int((p.x - from_.x) / s_), dy = int((p.y - from_.y) / s_); if (!dragging_) { if (std::abs(dx) + std::abs(dy) < 3) return 0; dragging_ = true; ev_->begin_drag(); } int grid = GetKeyState(VK_MENU) < 0 ? 0 : 16;
      if (drag_.k == Hit::Handle) ev_->set_rect(i_, resize(rc0_, drag_.i, dx, dy, kMinW, kMinH, grid)); else if (drag_.k == Hit::Body) ev_->set_rect(i_, move_by(rc0_, dx, dy, grid));
      else { auto a = content_area(wd_, false); auto sn = [&](float v) { return grid ? std::round(v * 100) / 100 : v; }; auto r = pc0_; if (drag_.k == Hit::PieceBody) { r.x = std::clamp(sn(r.x + dx / a.w), 0.f, 1 - r.w); r.y = std::clamp(sn(r.y + dy / a.h), 0.f, 1 - r.h); } else { r.w = std::clamp(sn(r.w + dx / a.w), .08f, 1 - r.x); r.h = std::clamp(sn(r.h + dy / a.h), .05f, 1 - r.y); } ev_->set_piece(i_, drag_.i, r); }
      return 0;
    }
    case WM_LBUTTONUP: if (!editing_) { bool tap = down_ && !moving_; down_ = false; drop(); if (tap && parts_) { int k = hud_hit(hud_rect(), x, y, hud_items(set_, snap_, look(), now_), hud_foot(set_, lift_)); if (k >= 0 && ev_->hud) ev_->hud(k); return 0; } if (auto q = hit(x, y); tap && q.k == Hit::PieceBody && ev_->tap) { auto r = piece_rect(q.i); ev_->tap(i_, q.i, {x - r.x, y - r.y, r.w, r.h}); } return 0; } if (drag_.k != Hit::None) { drag_ = {}; ReleaseCapture(); if (dragging_) { dragging_ = false; ev_->end_drag(); draw(); } } return 0;
    case WM_CAPTURECHANGED: if (!editing_) { if (HWND(l) != h) drop(); return 0; } if (dragging_ && HWND(l) != h) { drag_ = {}; dragging_ = false; ev_->end_drag(); draw(); } return 0;
    case WM_CLOSE: return 0;
  }
  return {};
}
