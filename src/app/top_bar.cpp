// SPDX-License-Identifier: GPL-3.0-only
#include "app/top_bar.h"
#include "app/bar_view.h"
#include "app/dock.h"
#include "app/icon_tile.h"
#include "app/installed.h"
#include "app/notch_skin.h"
#include "app/notch_view.h"
#include "app/power_panel.h"
#include "app/theme_view.h"
#include "core/app_name.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include <shlobj.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <format>
#include <map>
static float width_of(const TopItem& i, const wchar_t* font) {  // lățimile se țin minte: măsurarea ar ține treaz desenul Windows, adică vreo 10 MB
  static std::map<std::wstring, float> known; float w = 0; if (!i.text.empty()) { auto k = std::wstring(font) + (i.bold ? L"!" : L"|") + i.text; auto at = known.find(k); if (at == known.end()) { if (known.size() > 300) known.clear(); Canvas c(4, 4, 1, font); at = known.emplace(k, c.measure(i.text, {13.5f, 0, i.bold ? 700 : 550})).first; } w = at->second; }
  return w + (i.glyph ? 20.f : 0) + (i.kind == TopItem::Logo ? 20.f : 0) + 16;
}
std::vector<TopItem> top_items(const Live& l, const Settings& s, const Theme& t, const std::wstring& app, float W, float notch) {
  auto& p = s.top; auto& y = l.sys; std::vector<TopItem> a, b, out; a.push_back({TopItem::Logo}); a.push_back({TopItem::App, app.empty() ? kAppName : app.size() > 26 ? app.substr(0, 25) + L"…" : app, 0, 0, true}); if (p.menus) { a.push_back({TopItem::Windows, ro::kTopWindows}); a.push_back({TopItem::Go, ro::kTopGo}); a.push_back({TopItem::Themes, ro::kThemesWord}); a.push_back({TopItem::Guide, ro::kGuideWord}); a.push_back({TopItem::About, ro::kAboutWord}); }
  if (s.link_button) b.push_back({TopItem::Link, ro::kLinkCaps, 0xE71B, l.snap && !l.guard_lost && freshness_of(*l.snap, l.now) != Freshness::Stale ? 0 : t.high});  // galben: nu vin valori
  if (p.glucose && l.snap) { auto g = glance(*l.snap, s, t, l.guard_lost, l.hidden, l.now); static const wchar_t* ar[] = {L" ⇈", L" ↑", L" ↗", L" →", L" ↘", L" ↓", L" ⇊"}; b.push_back({TopItem::Glucose, g.value + (g.trend >= 0 && g.trend < 7 ? ar[g.trend] : L"") + (g.warn.empty() ? L"" : L" · " + g.warn), 0, g.warn.empty() ? g.color : t.high, true}); }
  if (p.status) { b.push_back({TopItem::Wifi, L"", wchar_t(y.wifi ? 0xE701 : y.online ? 0xE839 : 0xEB55), y.wifi || y.online ? 0 : t.high}); if (y.volume >= 0) b.push_back({TopItem::Sound, L"", volume_glyph(y)}); if (y.battery >= 0) { int k = std::clamp((y.battery + 5) / 10, 0, 10); b.push_back({TopItem::Battery, std::to_wstring(y.battery) + L"%", wchar_t(y.charging ? (k == 10 ? 0xEBB5 : 0xEBAB + k) : (k == 10 ? 0xEBAA : 0xEBA0 + k)), y.battery <= 20 && !y.charging ? t.low : 0}); } }
  b.push_back({TopItem::Search, L"", 0xE721}); b.push_back({TopItem::Control, L"", 0xE9E9}); if (p.clock) b.push_back({TopItem::Clock, date_short(l.now) + (s.notch.on && s.notch.clock ? L"" : L"  " + clock_hm(l.now)), 0, 0, true}); if (p.power) b.push_back({TopItem::Power, L"", 0xE7E8});
  float mid0 = (W - notch) / 2 - 8, mid1 = (W + notch) / 2 + 8, x = 8; for (auto& n = a[1].text; n.size() > 9;) { float w = 8; for (auto& i : a) w += width_of(i, t.font.c_str()); if (w <= mid0) break; if (n.back() == L'…') n.pop_back(); n.pop_back(); while (!n.empty() && n.back() == L' ') n.pop_back(); n += L'…'; }  // numele lung al unui program se scurtează, ca meniurile de după el să rămână
  for (auto& i : a) { float w = width_of(i, t.font.c_str()); if (x + w > mid0) break; i.r = {x, 0, w, kTopH}; x += w; out.push_back(i); }
  x = W - 8; std::vector<TopItem> r; for (size_t k = b.size(); k-- > 0;) { auto& i = b[k]; float w = width_of(i, t.font.c_str()); if (x - w < mid1) continue; x -= w; i.r = {x, 0, w, kTopH}; r.push_back(i); } out.insert(out.end(), r.rbegin(), r.rend()); return out;
}
std::vector<Gap> top_gaps(const std::vector<TopItem>& v, float W, float notch) { float a = 0, b = W; for (auto& i : v) if (i.r.x < W / 2) a = std::max(a, i.r.x + i.r.w); else b = std::min(b, i.r.x); std::vector<Gap> g; if (float e = (W - notch) / 2; e - a > 60) g.push_back({a + 14, e}); if (float e = (W + notch) / 2; b - e > 60) g.push_back({e, b - 14}); return g; }
void TopBar::set(const Settings& s, bool room) {
  set_ = s; room_ = room; if (!live_.snap) live_.snap = &none_; if (!s.top.on) { close(); return; } if (!w_.hwnd()) w_.create(L"Sus", WS_EX_TOPMOST | WS_EX_NOACTIVATE, {0, 0, 10, 10}, [this](HWND h, UINT m, WPARAM a, LPARAM b) { return msg(h, m, a, b); });
  s_ = scale_at({0, 0}); auto m = monitor_at({0, 0}); RectI r{m.x, m.y, m.w, int(kTopH * s_)}; auto id = theme_of(s).id; if (!(r == rc_) || id != theme_) { rc_ = r; theme_ = id; glass_.clear(); } SetWindowDisplayAffinity(w_.hwnd(), s.bar.discreet && s.top.glucose ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE); sig_.clear(); draw(); show();
}
void TopBar::close() { menu_.close(); w_.destroy(); edge_.destroy(); glass_ = {}; slide_ = 0; armed_ = near_ = in_ = false; trip_ = 0; }
bool TopBar::wanted() const { if (!w_.hwnd() || full_) return false; if (menu_.is_open()) return true; if (!set_.top.along) return room_ || !covered_; return bar_on_ ? bar_ : near_ || (!covered_ && set_.bar.hide != BarHide::Always); }
void TopBar::follow(bool on, bool v) { if (on == bar_on_ && v == bar_) return; bar_on_ = on; bar_ = v; show(); }
void TopBar::show() { if (!w_.hwnd()) return; if (full_) { KillTimer(w_.hwnd(), kSlide); slide_ = 0; w_.show(false); } else if (wanted() ? slide_ < 1 : slide_ > 0) SetTimer(w_.hwnd(), kSlide, 15, nullptr); arm(); }
void TopBar::arm() {  // o dungă nevăzută pe marginea de sus; dispare la prima atingere, ca apăsarea să ajungă la fereastra de dedesubt
  bool want = !wanted() && !full_ && !trip_; if (want == armed_ && (!want || edge_.hwnd())) return; armed_ = want; if (!want) { edge_.show(false); return; }
  if (!edge_.hwnd()) edge_.create(L"", WS_EX_TOPMOST | WS_EX_NOACTIVATE, {rc_.x, rc_.y, rc_.w, 2}, [this](HWND, UINT m, WPARAM, LPARAM) -> std::optional<LRESULT> { if (m == WM_MOUSEACTIVATE) return MA_NOACTIVATE; if (m == WM_MOUSEMOVE && armed_) { trip_ = GetTickCount64(); arm(); SetTimer(w_.hwnd(), kDwell, 50, nullptr); } return {}; });
  Canvas c(rc_.w, std::max(2, int(s_)), s_, L"Segoe UI"); float side = (c.w() - kNotchRoom) / 2; c.fill({0, 0, side, c.h()}, 0, 0x00000001); c.fill({side + kNotchRoom, 0, side, c.h()}, 0, 0x00000001); edge_.present(c, {rc_.x, rc_.y}); edge_.show(true);
}
void TopBar::timer(UINT_PTR id) {
  HWND h = w_.hwnd(); POINT p; GetCursorPos(&p); bool inside = p.x >= rc_.x && p.x < rc_.x + rc_.w && p.y >= rc_.y;
  if (id == kSlide) { bool want = wanted(); float was = slide_; slide_ = std::clamp(slide_ + (want ? .17f : -.15f), 0.f, 1.f); if (was == 0 && slide_ > 0) { draw(); w_.show(true); if (ev_.raised) ev_.raised(); } w_.shift({rc_.x, rc_.y - int((1 - slide_) * rc_.h * .6f)}, BYTE(slide_ * 255)); if (slide_ == (want ? 1.f : 0.f)) { KillTimer(h, kSlide); if (!want) { w_.show(false); hot_ = -1; } } return; }
  if (id == kDwell) {  // numai dacă mouse-ul chiar se oprește sus, nu când trece spre o filă sau trage o fereastră
    bool at = inside && p.y < rc_.y + std::max(2, int(2 * s_)); auto now = GetTickCount64(); if (!at || wanted()) { KillTimer(h, kDwell); trip_ = 0; arm(); return; } if (GetAsyncKeyState(VK_LBUTTON) & 0x8000) { trip_ = now; return; } if (now - trip_ < 320) return; KillTimer(h, kDwell); trip_ = 0; near_ = true; if (ev_.over) ev_.over(true); show(); SetTimer(h, kLeave, 500, nullptr); return; }
  if (id == kLeave) { if ((inside && p.y < rc_.y + rc_.h) || menu_.is_open()) { SetTimer(h, kLeave, 250, nullptr); return; } KillTimer(h, kLeave); near_ = in_ = false; if (ev_.over) ev_.over(false); show(); }
}
void TopBar::around(bool c, bool f) { if (c == covered_ && f == full_) return; covered_ = c; full_ = f; if (f) menu_.close(); show(); }
void TopBar::live(const Live& l, const std::wstring& app) { live_ = l; live_.hidden = set_.bar.discreet && !in_; if (!live_.snap) live_.snap = &none_; app_ = app; if (!w_.hwnd()) return; auto t = theme_of(set_); std::wstring s; for (auto& i : top_items(live_, set_, t, app_, rc_.w / s_, kNotchRoom)) s += i.text + wchar_t(i.glyph ? i.glyph : L' ') + std::to_wstring(i.color); if (s != sig_) draw(); }
void TopBar::draw() {
  if (!w_.hwnd() || slide_ <= 0) return; auto t = theme_of(set_); v_ = top_items(live_, set_, t, app_, rc_.w / s_, kNotchRoom); sig_.clear(); for (auto& i : v_) sig_ += i.text + wchar_t(i.glyph ? i.glyph : L' ') + std::to_wstring(i.color);
  bool own = notch_skin(t).own && notch_skin(t).top; if (own) glass_ = {}; else if (glass_.empty()) { auto bg = wallpaper_crop(rc_); auto st = themed(glass_style("mat", 0, s_), t); st.edge = 1; st.strength = 0; st.tint = std::max(st.tint, .42f); glass_ = make_glass(bg, rc_.w, rc_.h, readable(st, bg, t.light)); for (int x = 0; x < rc_.w; ++x) for (int y : {0, 1, 2}) glass_[size_t(y) * rc_.w + x] = glass_[size_t(3) * rc_.w + x]; }
  Canvas c(rc_.w, rc_.h, s_, t.font, own ? nullptr : glass_.data()); if (own) draw_top_skin(c, t, top_gaps(v_, c.w(), kNotchRoom)); else c.line({0, kTopH - .5f}, {c.w(), kTopH - .5f}, t.neon ? with_alpha(t.accent, .55f) : with_alpha(t.ink, .16f), 1); static const Picture& logo = own_icon("hud");
  for (size_t k = 0; k < v_.size(); ++k) { auto& i = v_[k]; if (int(k) == hot_ || int(k) == open_) c.fill({i.r.x + 1, 3, i.r.w - 2, kTopH - 6}, 7, with_alpha(t.ink, int(k) == open_ ? .24f : .14f)); uint32_t col = i.color ? i.color : t.ink; float x = i.r.x + 8; if (i.kind == TopItem::Logo) { draw_icon(c, logo, {x, 4, 20, 20}); continue; } if (i.glyph) { c.glyph(i.glyph, {x - 1, 0, 20, kTopH}, 14.5f, col); x += 20; } if (!i.text.empty()) c.text(i.text, {x, 0, i.r.w, kTopH - 1}, {13.5f, col, i.bold ? 700 : 550}); }
  w_.present(c, {rc_.x, rc_.y - int((1 - slide_) * rc_.h * .6f)}, BYTE(slide_ * 255));
}
int TopBar::at(float x) const { for (size_t i = 0; i < v_.size(); ++i) if (x >= v_[i].r.x && x < v_[i].r.x + v_[i].r.w) return int(i); return -1; }
RectI TopBar::box(int i) const { auto& r = v_[size_t(i)].r; return {rc_.x + int(r.x * s_), rc_.y, int(r.w * s_), rc_.h}; }
static std::wstring folder(REFKNOWNFOLDERID id) { PWSTR p = nullptr; std::wstring r; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p))) r = p; CoTaskMemFree(p); return r; }
void TopBar::press(int i, bool) {
  if (i < 0 || size_t(i) >= v_.size()) return; if (menu_.is_open()) { bool same = open_ == i; menu_.close(); open_ = -1; draw(); if (same) return; } if (last_ == i && GetTickCount64() - shut_ < 350) return; auto b = box(i); POINT p{b.x + b.w / 2, b.y + b.h}; std::vector<MenuRow> r; auto apps = ev_.apps ? ev_.apps() : std::vector<BarApp>{}; auto title = [](HWND h) { wchar_t t[120] = L""; GetWindowTextW(h, t, 120); return std::wstring(t); };
  switch (v_[size_t(i)].kind) {
    case TopItem::Power: r = power_rows(ev_.power); break;
    case TopItem::Logo: { r = {{ro::kTopSettings, ev_.settings, 0xE713}, {ro::kTopHud, ev_.hud, 0xEA3A}, {ro::kHelpMenu, ev_.help, 0xE724}, {ro::kGroupsMenu, ev_.groups, 0xE716}, {ro::kTipsHead, ev_.tips, 0xEA80}, {ro::kStart, ev_.launcher, 0xE80A}, {ro::kFilesApp, [this] { ev_.files(L""); }, 0xE8B7}, {L"", nullptr, 0, false, true}, {ro::kGuideWord, ev_.guide, 0xE897}, {ro::kAboutProgram, ev_.about, 0xE946}, {L"", nullptr, 0, false, true}, {ro::kToWindows, ev_.windows, 0xE7F4}, {L"", nullptr, 0, false, true}, {ro::kExit, ev_.quit, 0xE711, false, false, true}}; if (!set_.top.power) { auto v = power_rows(ev_.power, false); v.push_back({L"", nullptr, 0, false, true}); r.insert(r.end() - 1, std::make_move_iterator(v.begin()), std::make_move_iterator(v.end())); } break; }
    case TopItem::App: for (auto& a : apps) if (a.active) { r.push_back({a.name, nullptr}); for (size_t k = 0; k < a.windows.size() && k < 10; ++k) r.push_back({title(a.windows[k]), [h = a.windows[k]] { show_window(h); }, 0xE737, k == 0}); HWND h = a.windows.empty() ? nullptr : a.windows[0]; r.push_back({L"", nullptr, 0, false, true}); r.push_back({ro::kTopMin, [h] { ShowWindowAsync(h, SW_MINIMIZE); }, 0xE921}); r.push_back({ro::kTopMax, [h] { ShowWindowAsync(h, IsZoomed(h) ? SW_RESTORE : SW_MAXIMIZE); }, 0xE922}); r.push_back({ro::kCloseWindow, [h] { PostMessageW(h, WM_CLOSE, 0, 0); }, 0xE8BB, false, false, true}); } if (r.empty()) { ev_.settings(); return; } break;
    case TopItem::Windows: { size_t n = 0; for (auto& a : apps) for (auto h : a.windows) if (n++ < 14) { auto t = title(h); r.push_back({t.empty() ? a.name : t, [h] { show_window(h); }, 0xE737, a.active && h == a.windows[0]}); } if (r.empty()) r.push_back({ro::kTopNoWindows, nullptr}); r.push_back({L"", nullptr, 0, false, true}); r.push_back({ro::kTopDesktop, [] { INPUT k[4]{}; for (auto& x : k) x.type = INPUT_KEYBOARD; k[0].ki.wVk = k[3].ki.wVk = VK_LWIN; k[1].ki.wVk = k[2].ki.wVk = 'D'; k[2].ki.dwFlags = k[3].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(4, k, sizeof(INPUT)); }, 0xE7F4}); break; }
    case TopItem::Go: for (auto& [n, id, g] : {std::tuple{ro::kHomeDir, &FOLDERID_Profile, 0xE80F}, {ro::kDesktopDir, &FOLDERID_Desktop, 0xE8FC}, {ro::kDocsDir, &FOLDERID_Documents, 0xE8A5}, {ro::kDownDir, &FOLDERID_Downloads, 0xE896}, {ro::kPicsDir, &FOLDERID_Pictures, 0xE8B9}, {ro::kMusicDir, &FOLDERID_Music, 0xEC4F}, {ro::kFilmsDir, &FOLDERID_Videos, 0xE8B2}}) r.push_back({n, [this, f = folder(*id)] { ev_.files(f); }, wchar_t(g)}); r.push_back({L"", nullptr, 0, false, true}); r.push_back({ro::kThisPc, [this] { ev_.files(L"::laptop"); }, 0xE7F8}); break;
    case TopItem::Themes: { auto now = theme_of(set_).id; for (int k = 0; k < kThemes; ++k) { auto& t = theme_card(k); r.push_back({t.name, [this, id = std::string(t.id)] { ev_.theme(id); }, 0, now == t.id}); } r.push_back({L"", nullptr, 0, false, true}); r.push_back({ro::kAllThemes, ev_.gallery, 0xE790}); r.push_back({L"", nullptr, 0, false, true}); r.push_back({ro::kToWindows, ev_.windows, 0xE7F4}); break; }
    case TopItem::Glucose: ev_.glucose(p, b); return; case TopItem::Wifi: case TopItem::Sound: case TopItem::Battery: case TopItem::Control: ev_.control(p, b); return; case TopItem::Search: ev_.launcher(); return; case TopItem::Link: if (ev_.link) ev_.link(); return; case TopItem::Clock: ev_.notch_today(); return; case TopItem::Guide: if (ev_.guide) ev_.guide(); return; case TopItem::About: if (ev_.about) ev_.about(); return; }
  open_ = i; draw(); open_menu(menu_, p, theme_of(set_), std::move(r), [this] { last_ = open_; shut_ = GetTickCount64(); open_ = -1; draw(); show(); SetTimer(w_.hwnd(), kLeave, 250, nullptr); }, BarSide::Top);
}
std::optional<LRESULT> TopBar::msg(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) { case WM_TIMER: timer(w); return 0; case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_CLOSE: return 0; case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, IDC_ARROW)); return TRUE;
    case WM_MOUSEMOVE: { if (!in_) { in_ = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); near_ = true; SetTimer(h, kLeave, 500, nullptr); if (ev_.over) ev_.over(true); if (set_.bar.discreet) live_.hidden = false; } int k = at(GET_X_LPARAM(l) / s_); if (k != hot_) { hot_ = k; draw(); } return 0; } case WM_MOUSELEAVE: SetTimer(h, kLeave, 150, nullptr); in_ = false; hot_ = -1; live_.hidden = set_.bar.discreet; draw(); return 0; case WM_LBUTTONUP: press(at(GET_X_LPARAM(l) / s_), false); return 0; }
  return {};
}
