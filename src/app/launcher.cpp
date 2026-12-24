// SPDX-License-Identifier: GPL-3.0-only
#include "app/launcher.h"
#include "core/safely.h"
#include "app/glass.h"
#include "app/icon_store.h"
#include "app/icon_styles.h"
#include "app/installed.h"
#include "app/menu.h"
#include "core/app_name.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include "ui/layered.h"
#include "ui/panel.h"
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <thread>
static constexpr float kTop = 184, kBottom = 156, kCellH = 122, kSide = 150, kTile = 78;
void LaunchView::apps(std::vector<LaunchApp> v) { all_ = std::move(v); int p = page_; again(); page(p); }
void LaunchView::again() { shown_ = pick_apps(all_, cat_, query_); row_ = false; if (query_.empty() && cat_ == LaunchCat::All && !recent_.empty()) {
    std::vector<int> r; for (auto& u : recent_) { int at = -1; for (size_t i = 0; i < all_.size() && at < 0; ++i) if (all_[i].target == u.target) at = int(i); auto n = fold(u.name); for (size_t i = 0; i < all_.size() && at < 0; ++i) if (fold(all_[i].name) == n) at = int(i); if (at >= 0 && std::find(r.begin(), r.end(), at) == r.end() && r.size() < kCols) r.push_back(at); }
    if (!r.empty()) { row_ = true; r.resize(kCols, -1); shown_.insert(shown_.begin(), r.begin(), r.end()); } } page_ = 0; sel_ = query_.empty() || shown_.empty() ? -1 : 0; hot_ = {}; }
void LaunchView::type(const std::wstring& t) { if (query_.size() + t.size() <= 60) { query_ += t; again(); } }
void LaunchView::erase() { if (!query_.empty()) { query_.pop_back(); if (!query_.empty() && query_.back() >= 0xD800 && query_.back() <= 0xDBFF) query_.pop_back(); again(); } }
int LaunchView::rows() const { return std::max(1, int((h_ - kTop - kBottom) / kCellH)); }
int LaunchView::pages() const { return std::max(1, (int(shown_.size()) + per_page() - 1) / per_page()); }
void LaunchView::page(int p) { page_ = std::clamp(p, 0, pages() - 1); if (sel_ >= 0) sel_ = std::clamp(sel_, page_ * per_page(), std::max(page_ * per_page(), std::min(int(shown_.size()), (page_ + 1) * per_page()) - 1)); hot_ = {}; }
void LaunchView::next_category(int s) { category(LaunchCat((int(cat_) + s + kLaunchCats) % kLaunchCats)); }
void LaunchView::move(int dx, int dy) { int n = int(shown_.size()); if (!n) return; if (sel_ < 0) { sel_ = page_ * per_page(); return; } int to = sel_ + dx + dy * kCols; if (to < 0 || to >= n) to = dy ? sel_ : std::clamp(to, 0, n - 1); while (dx > 0 && to < n - 1 && shown_[size_t(to)] < 0) ++to; while (to > 0 && shown_[size_t(to)] < 0) --to; sel_ = to; page_ = sel_ / per_page(); }
const LaunchApp* LaunchView::selected() const { return app(sel_); }
std::vector<std::wstring> LaunchView::on_page() const { std::vector<std::wstring> v; int a = page_ * per_page(); for (int i = a; i < std::min(int(shown_.size()), a + per_page()); ++i) if (shown_[size_t(i)] >= 0) v.push_back(all_[size_t(shown_[size_t(i)])].target); return v; }
RectF LaunchView::cell(int s) const { float cw = (w_ - 2 * kSide) / kCols; return {kSide + float(s % kCols) * cw, kTop + float(s / kCols) * kCellH, cw, kCellH}; }
RectF LaunchView::chip(int i) const { static const float w[kLaunchCats] = {70, 74, 84, 108, 76, 76, 78}; float all = 8 * (kLaunchCats - 1), x; for (float q : w) all += q; x = (w_ - all) / 2; for (int k = 0; k < i; ++k) x += w[k] + 8; return {x, 124, w[i], 32}; }
RectF LaunchView::dot(int i) const { float n = float(pages()); return {w_ / 2 - n * 11 + float(i) * 22, h_ - kBottom + 8, 22, 26}; }
LaunchView::Hit LaunchView::at(float x, float y) const {
  auto in = [&](RectF r) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }; if (in(search())) return {Search, 0}; if (in(power())) return {PowerKey, 0}; if (query_.empty()) for (int i = 0; i < kLaunchCats; ++i) if (in(chip(i))) return {Category, i}; if (pages() > 1) for (int i = 0; i < pages(); ++i) if (in(dot(i))) return {Dot, i};
  for (int s = 0; s < per_page(); ++s) { int i = page_ * per_page() + s; if (size_t(i) >= shown_.size()) break; if (shown_[size_t(i)] < 0) continue; auto r = cell(s); if (in({r.x + r.w / 2 - 62, r.y, 124, r.h - 8})) return {App, i}; } return {};
}
bool LaunchView::hover(Hit h) { if (h == hot_) return false; hot_ = h; return true; }
void LaunchView::draw(Canvas& c, const Theme& t, bool caret) const {
  uint32_t ink = 0xFFFFFFFF; auto glass = [&](RectF r, float rad, float a) { c.fill(r, rad, with_alpha(0xFFFFFFFF, a)); c.stroke({r.x + .5f, r.y + .5f, r.w - 1, r.h - 1}, rad, 0xFFFFFF50, 1); c.line({r.x + rad, r.y + 1}, {r.x + r.w - rad, r.y + 1}, 0xFFFFFF66, 1); };
  auto s = search(); glass(s, 22, .15f); c.glyph(0xE721, {s.x + 14, s.y, 24, s.h}, 16, ink); TextStyle st{17, ink, 500}; if (query_.empty()) { c.text(ro::kSearchApps, {s.x + 48, s.y, s.w - 60, s.h}, {16, 0xFFFFFFC8, 450}); if (caret) c.fill({s.x + 46, s.y + 12, 1.6f, 20}, .8f, t.mark); } else { float w = std::min(c.measure(query_, st), s.w - 66); c.clip({s.x + 46, s.y, s.w - 58, s.h}); c.text(query_, {s.x + 48, s.y, s.w, s.h}, st); c.unclip(); if (caret) c.fill({s.x + 50 + w, s.y + 12, 1.6f, 20}, .8f, t.mark); }
  auto p = power(); glass(p, 20, hot_.kind == PowerKey ? .26f : .13f); c.glyph(0xE7E8, {p.x + 14, p.y, 22, p.h}, 15, ink); c.text(ro::kPower, {p.x + 42, p.y, p.w - 48, p.h}, {14.5f, ink, 600});
  if (auto v = result()) { RectF r{w_ / 2 - 230, 118, 460, 46}; glass(r, 16, .18f); c.text(L"= " + show_number(*v), {r.x + 20, r.y, r.w - 200, r.h}, {23, ink, 700}); c.text(ro::kCalcHow, {r.x + r.w - 190, r.y, 172, r.h}, {12.5f, 0xFFFFFFD0, 500, Align::Right}); }
  else if (query_.empty()) for (int i = 0; i < kLaunchCats; ++i) { auto r = chip(i); bool on = int(cat_) == i; if (on) c.fill(r, 16, 0xFFFFFFE6); else glass(r, 16, hot_ == Hit{Category, i} ? .24f : .10f); c.text(ro::kLaunchCat[i], r, {13.5f, on ? 0x14202EFF : ink, on ? 700 : 550, Align::Center}); }
  if (shown_.empty() && !result()) c.text(ro::kNoApps, {0, h_ * .42f, w_, 30}, {18, 0xFFFFFFDC, 500, Align::Center});
  if (row_ && page_ == 0) { c.text(ro::kRecentApps, {kSide + 12, kTop - 25, 300, 20}, {13, 0xFFFFFFCC, 650}); c.line({kSide + 12, kTop + kCellH - 5}, {w_ - kSide - 12, kTop + kCellH - 5}, 0xFFFFFF38, 1); }
  for (int k = 0; k < per_page(); ++k) {
    int i = page_ * per_page() + k; if (size_t(i) >= shown_.size()) break; if (shown_[size_t(i)] < 0) continue; auto& a = all_[size_t(shown_[size_t(i)])]; auto r = cell(k); float cx = r.x + r.w / 2; bool hot = hot_ == Hit{App, i}, on = i == sel_; if (hot || on) c.fill({cx - 62, r.y, 124, r.h - 8}, 20, on ? 0xFFFFFF33 : 0xFFFFFF1C);
    float z = hot ? kTile + 4 : kTile; RectF q{cx - z / 2, r.y + 8 + (kTile - z) / 2, z, z}; auto it = icons_.find(a.target); if (it != icons_.end() && !it->second.empty()) draw_icon(c, it->second, q); else { c.push({q.x, q.y}, z / 120); c.shape(kTilePath, 0xFFFFFF30); c.pop(); c.text(a.name.substr(0, 1), q, {30, 0xFFFFFFE0, 700, Align::Center}); }
    TextStyle n{13.5f, ink, 550, Align::Center}; std::wstring name = a.name; while (name.size() > 4 && c.measure(name, n) > r.w - 14) name = name.substr(0, name.size() - 2) + L"…"; c.text(name, {r.x + 4, r.y + kTile + 12, r.w - 8, 22}, n);
  }
  if (int n = pages(); n > 1) for (int i = 0; i < n; ++i) { auto d = dot(i); c.circle({d.x + 11, d.y + 13}, i == page_ ? 4.4f : 3.6f, i == page_ ? 0xFFFFFFFF : 0xFFFFFF6E); }
}
namespace {
constexpr UINT kList = WM_APP + 1; constexpr UINT_PTR kFade = 1, kIcons = 2, kBlink = 3;
struct Launcher {
  RunOptions opt; Settings set; Theme th; RectI mon; float s; LaunchView v; Layered w, ghost; Panel menu; int grab = -1; POINT from{}; bool dragging = false, over = false; HWND bar = nullptr; IconStore store; std::vector<uint32_t> back; std::vector<HANDLE> helpers; std::map<std::wstring, bool> asked; int fade = 0, px; bool leaving = false, busy = false, caret = true, ready = false; std::function<void()> after;
  static POINT here() { POINT p; GetCursorPos(&p); return p; }
  explicit Launcher(const RunOptions& o) : opt(o), set(load_settings(o.dir)), th((wear_colors(set), theme_of(set))), mon(monitor_at({0, 0})), s(scale_at({0, 0})), v(mon.w / s, mon.h / s), store(o.dir / L"iconite"), px(icon_step(int(kTile * s))) {
    int bw = std::max(64, mon.w / 8), bh = std::max(40, mon.h / 8); auto small = wallpaper_view(mon, bw, bh); soften(small, bw, bh, std::max(3, bw / 42)); Canvas b(mon.w, mon.h, 1, th.font); b.picture(small.data(), bw, bh, {0, 0, float(mon.w), float(mon.h)}); b.fill({0, 0, float(mon.w), float(mon.h)}, 0, th.bright ? 0x3A1830A8 : 0x06101E78); back = b.pixels(); for (auto& p : back) p |= 0xFF000000;
    std::ifstream f(o.dir / L"programe.txt", std::ios::binary); std::stringstream t; t << f.rdbuf(); { Recent r(o.dir / L"recente.txt"); r.load(); if (set.look.recent) v.recent(r.items()); }
    w.create(launcher_title(!o.demo.empty()).c_str(), 0, mon, [this](HWND h, UINT m, WPARAM a, LPARAM b2) { return msg(h, m, a, b2); }); give(read_apps(t.str()));  // după ce există fereastra: ceasul care aduce iconițele îi aparține ei
    std::thread([h = w.hwnd(), d = o.dir] { auto* p = new std::vector<LaunchApp>(); safely([&] { *p = installed_apps(); }); if (!p->empty()) { std::ofstream q(d / L"programe.txt", std::ios::binary | std::ios::trunc); q << save_apps(*p); } if (!PostMessageW(h, kList, 0, LPARAM(p))) delete p; }).detach();
    draw(1); w.show(true); SetForegroundWindow(w.hwnd()); SetFocus(w.hwnd()); SetTimer(w.hwnd(), kFade, 15, nullptr); SetTimer(w.hwnd(), kBlink, 530, nullptr);
  }
  ~Launcher() { for (auto h : helpers) CloseHandle(h); }
  void give(std::vector<LaunchApp> a) { bool files = false; for (auto& x : a) files |= x.target == kOurFiles; if (!files) { a.push_back({ro::kFilesApp, kOurFiles, LaunchCat::Tools}); a.push_back({ro::kOurSettings, kOurSettings, LaunchCat::Tools}); sort_apps(a); } std::map<std::wstring, bool> pins; for (auto& p : set.bar.pins) { pins[p.target] = true; if (auto i = identify(p.target); !i.aumid.empty()) pins[L"shell:AppsFolder\\" + i.aumid] = true; else pins[p.name] = true; } for (auto& x : a) x.pinned = pins.count(x.target) || pins.count(x.name) || x.target == kOurFiles; v.apps(std::move(a)); icons(); }
  std::string own(const std::wstring& t) const { if (t == kOurFiles) return tinted("fisiere", th.id); if (t == kOurSettings || t.find(L"windows.immersivecontrolpanel_") != t.npos) return "setari"; return {}; }
  Picture dress(Picture p) const { return style_icon(p, icon_style(set, th), px, th); }
  void icons() { std::vector<IconWant> want; for (auto& t : v.on_page()) { if (!asked.emplace(t, true).second) continue; if (auto o = own(t); !o.empty()) { v.icon(t, own_icon_as(o, icon_style(set, th), th)); continue; } if (auto p = store.get(t, L"", px); !p.empty()) { v.icon(t, dress(std::move(p))); continue; } want.push_back({t, t}); } if (want.empty()) return; if (HANDLE h = ask_icons(store, px, want)) { helpers.push_back(h); for (auto& x : want) asked[x.key] = false; SetTimer(w.hwnd(), kIcons, 120, nullptr); } }
  void take() { bool any = false; std::erase_if(helpers, [](HANDLE h) { if (WaitForSingleObject(h, 0) == WAIT_TIMEOUT) return false; CloseHandle(h); return true; }); for (auto& [t, done] : asked) if (!done) if (auto p = store.get(t, L"", px); !p.empty()) { v.icon(t, dress(std::move(p))); done = any = true; } if (helpers.empty()) { KillTimer(w.hwnd(), kIcons); for (auto& [t, done] : asked) done = true; } if (any) draw(); }
  void draw(BYTE a = 255) { Canvas c(mon.w, mon.h, s, th.font, back.data()); v.draw(c, th, caret); w.present(c, {mon.x, mon.y}, ready ? 255 : a); }
  void alpha(BYTE a) { BLENDFUNCTION f{AC_SRC_OVER, 0, a, AC_SRC_ALPHA}; UpdateLayeredWindow(w.hwnd(), nullptr, nullptr, nullptr, nullptr, nullptr, 0, &f, ULW_ALPHA); }
  void leave(std::function<void()> f = nullptr) { if (leaving) return; leaving = true; after = std::move(f); menu.close(); fade = 5; SetTimer(w.hwnd(), kFade, 15, nullptr); }
  void changed() { icons(); caret = true; draw(); }
  void open(const LaunchApp& a, bool admin = false) {
    auto t = a.target; leave([this, t, admin] { if (t == kOurFiles) { spawn(L"--fisiere"); return; } if (t == kOurSettings) { if (HWND h = FindWindowW(kAppWindow, opt.demo.empty() ? L"" : L"demo")) { AllowSetForegroundWindow(ASFW_ANY); PostMessageW(h, WM_APP + 3, 0, 0); } return; } if (admin) open_as_admin(t); else launch_app(t); });
  }
  void spawn(const wchar_t* what) const { wchar_t e[MAX_PATH]; GetModuleFileNameW(nullptr, e, MAX_PATH); std::wstring c = L"\"" + std::wstring(e) + L"\" " + what + L" --dir \"" + opt.dir.wstring() + L"\"" + (opt.demo.empty() ? L"" : L" --demo " + std::wstring(opt.demo.begin(), opt.demo.end())); STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{}; if (CreateProcessW(e, c.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) { AllowSetForegroundWindow(pi.dwProcessId); CloseHandle(pi.hThread); CloseHandle(pi.hProcess); } }
  void tell(ULONG_PTR what, const LaunchApp& a) { HWND h = FindWindowW(kAppWindow, opt.demo.empty() ? L"" : L"demo"); if (!h) return; auto t = a.name + L"\n" + a.target; COPYDATASTRUCT d{what, DWORD(t.size() * 2), t.data()}; DWORD_PTR r; SendMessageTimeoutW(h, WM_COPYDATA, 0, LPARAM(&d), SMTO_ABORTIFHUNG, 1500, &r); set = load_settings(opt.dir); auto all = std::vector<LaunchApp>(); std::ifstream f(opt.dir / L"programe.txt", std::ios::binary); std::stringstream b; b << f.rdbuf(); give(read_apps(b.str())); draw(); }
  void send(ULONG_PTR what, const std::wstring& t) { if (HWND h = FindWindowW(kAppWindow, opt.demo.empty() ? L"" : L"demo")) { COPYDATASTRUCT d{what, DWORD(t.size() * 2), const_cast<wchar_t*>(t.data())}; DWORD_PTR r; SendMessageTimeoutW(h, WM_COPYDATA, 0, LPARAM(&d), SMTO_ABORTIFHUNG, 1500, &r); set = load_settings(opt.dir); } }
  // Tras în bară: o iconiță mică merge după mouse; bara stă la vedere cât e deschis lansatorul
  HWND find_bar() const { DWORD pid = 0; GetWindowThreadProcessId(FindWindowW(kAppWindow, opt.demo.empty() ? L"" : L"demo"), &pid); for (HWND h = nullptr; pid && (h = FindWindowExW(nullptr, h, kAppName, L"Bara")) != nullptr;) { DWORD q = 0; GetWindowThreadProcessId(h, &q); if (q == pid && IsWindowVisible(h)) return h; } return nullptr; }
  bool on_bar(POINT p) const { RECT r; return bar && GetWindowRect(bar, &r) && InflateRect(&r, int(14 * s), int(14 * s)) && PtInRect(&r, p); }
  void carry(POINT p) {
    bool now = on_bar(p); int z = int((now ? 74 : 64) * s), hh = z + int(30 * s), wd = int(190 * s); POINT at{p.x - wd / 2, p.y - z / 2}; if (!dragging || now != over) { over = now; auto* a = v.app(grab); if (!a) return; if (!dragging) { dragging = true; ghost.create(L"", WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, {at.x, at.y, wd, hh}, [](HWND, UINT, WPARAM, LPARAM) -> std::optional<LRESULT> { return {}; }); }
      Canvas c(wd, hh, s, th.font); RectF q{(c.w() - z / s) / 2, 0, z / s, z / s}; if (auto* i = v.icon_of(a->target)) draw_icon(c, *i, q, .94f); else { c.fill(q, 16, 0xFFFFFF50); c.text(a->name.substr(0, 1), q, {28, 0xFFFFFFFF, 700, Align::Center}); } if (now) { c.fill({(c.w() - 128) / 2, q.h + 4, 128, 24}, 9, 0x0B1624F0); c.text(ro::kPinBar, {(c.w() - 128) / 2, q.h + 4, 128, 24}, {12.5f, 0xFFFFFFFF, 650, Align::Center}); } ghost.present(c, at); ghost.show(true); return; }
    SetWindowPos(ghost.hwnd(), HWND_TOPMOST, at.x, at.y, 0, 0, SWP_NOSIZE | SWP_NOACTIVATE); }
  void let_go(POINT p, bool keep) { auto* a = v.app(grab); if (keep && a && on_bar(p)) { auto e = *a; send(kTellDrop, e.name + L"\n" + e.target + L"\n" + std::to_wstring(p.x) + L" " + std::to_wstring(p.y)); std::vector<LaunchApp> all; std::ifstream f(opt.dir / L"programe.txt", std::ios::binary); std::stringstream b; b << f.rdbuf(); give(read_apps(b.str())); } dragging = over = false; grab = -1; ghost.destroy(); draw(); }
  void popup(POINT p, std::vector<MenuRow> r) { busy = true; open_menu(menu, p, th, std::move(r), [this] { busy = false; SetForegroundWindow(w.hwnd()); }); }
  void power(POINT p) { auto act = [this](Power q) { return [this, q] { leave([this, q] { if (opt.demo.empty()) do_power(q); }); }; }; auto sure = [this, p, act](const wchar_t* t, Power q) { return [this, p, t, act, q] { popup(p, {{t, act(q), 0xE7E8, false, false, true}, {ro::kNo, [] {}, 0xE711}}); }; }; popup(p, {{ro::kLockPc, act(Power::Lock), 0xE72E}, {ro::kSleep, act(Power::Sleep), 0xE708}, {L"", nullptr, 0, false, true}, {ro::kSignOut, sure(ro::kSureSignOut, Power::SignOut), 0xF3B1}, {ro::kRestart, sure(ro::kSureRestart, Power::Restart), 0xE777}, {ro::kShutdown, sure(ro::kSureShutdown, Power::Shutdown), 0xE7E8, false, false, true}}); }
  void enter() { if (auto r = v.result()) { auto t = show_number(*r); std::erase(t, thousand_sign()); if (OpenClipboard(w.hwnd())) { EmptyClipboard(); if (HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (t.size() + 1) * 2)) { if (void* p = GlobalLock(g)) { memcpy(p, t.c_str(), (t.size() + 1) * 2); GlobalUnlock(g); } if (!SetClipboardData(CF_UNICODETEXT, g)) GlobalFree(g); } CloseClipboard(); } leave(); return; } if (auto* a = v.selected()) open(*a); }
  std::optional<LRESULT> msg(HWND h, UINT m, WPARAM a, LPARAM l) {
    float x = GET_X_LPARAM(l) / s, y = GET_Y_LPARAM(l) / s; POINT at{mon.x + GET_X_LPARAM(l), mon.y + GET_Y_LPARAM(l)}; switch (m) {
      case kList: { std::unique_ptr<std::vector<LaunchApp>> p(reinterpret_cast<std::vector<LaunchApp>*>(l)); if (!leaving) { give(std::move(*p)); draw(ready ? 255 : BYTE(std::clamp(fade * 28, 1, 255))); } return 0; }
      case WM_TIMER: if (a == kFade) { fade += leaving ? -1 : 1; if (leaving && fade <= 0) { KillTimer(h, kFade); w.show(false); if (after) after(); PostQuitMessage(0); return 0; } if (!leaving && fade >= 9) { KillTimer(h, kFade); ready = true; alpha(255); return 0; } alpha(BYTE(std::clamp(fade * (leaving ? 48 : 28), 1, 255))); } else if (a == kIcons) take(); else if (a == kBlink && ready && !leaving) { caret = !caret; draw(); } return 0;
      case WM_ACTIVATE: if (LOWORD(a) == WA_INACTIVE && ready && !busy && !menu.is_open()) leave(); return {};
      case WM_LBUTTONDOWN: { auto k = v.at(x, y); auto* q = k.kind == LaunchView::App ? v.app(k.i) : nullptr; from = at; grab = q && (q->target.starts_with(L"shell:AppsFolder\\") || (q->target.size() > 3 && q->target[1] == L':')) ? k.i : -1; if (grab >= 0) { bar = find_bar(); SetCapture(h); } return 0; }
      case WM_CAPTURECHANGED: if (HWND(l) != h && (dragging || grab >= 0)) let_go({}, false); return 0;
      case WM_MOUSEMOVE: if (grab >= 0 && (a & MK_LBUTTON)) { if (dragging || std::abs(at.x - from.x) + std::abs(at.y - from.y) > int(8 * s)) { carry(at); return 0; } } if (!leaving && v.hover(v.at(x, y))) draw(); return 0;
      case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, v.at(here().x / s, here().y / s).kind == LaunchView::None ? IDC_ARROW : IDC_HAND)); return TRUE;
      case WM_LBUTTONUP: { if (dragging) { let_go(at, true); if (GetCapture() == h) ReleaseCapture(); return 0; } grab = -1; if (GetCapture() == h) ReleaseCapture(); auto k = v.at(x, y); if (k.kind == LaunchView::App) { if (auto* q = v.app(k.i)) open(*q); } else if (k.kind == LaunchView::Category) { v.category(LaunchCat(k.i)); changed(); } else if (k.kind == LaunchView::Dot) { v.page(k.i); changed(); } else if (k.kind == LaunchView::PowerKey) power({mon.x + mon.w - LONG(96 * s), mon.y + LONG(112 * s)}); else if (k.kind == LaunchView::None) leave(); return 0; }
      case WM_RBUTTONUP: { auto k = v.at(x, y); auto* q = k.kind == LaunchView::App ? v.app(k.i) : nullptr; if (!q) { if (k.kind == LaunchView::None) popup(here(), {{ro::kRecentApps, [this] { bool on = !set.look.recent; send(kTellRecent, on ? L"1\n" : L"0\n"); Recent r(opt.dir / L"recente.txt"); r.load(); v.recent(set.look.recent ? r.items() : std::vector<Used>{}); changed(); }, 0xE81C, set.look.recent}, {ro::kForgetRecent, [this] { send(kTellRecent, L"x\n"); v.recent({}); changed(); }, 0xE74D}}); return 0; } auto e = *q; std::vector<MenuRow> r{{e.name, nullptr}, {ro::kOpenApp, [this, e] { open(e); }, 0xE8A7}}; bool own_ = e.target.starts_with(L"dl:"); if (!own_) { r.push_back({ro::kAsAdmin, [this, e] { open(e, true); }, 0xE7EF}); r.push_back({L"", nullptr, 0, false, true}); r.push_back({e.pinned ? ro::kUnpinBar : ro::kPinBar, [this, e] { tell(e.pinned ? kTellUnpin : kTellPin, e); }, wchar_t(e.pinned ? 0xE77A : 0xE718)}); } popup(here(), std::move(r)); return 0; }
      case WM_MOUSEWHEEL: v.page(v.page() + (GET_WHEEL_DELTA_WPARAM(a) > 0 ? -1 : 1)); changed(); return 0;
      case WM_CHAR: if (a >= 32 && a != 127) { v.type(std::wstring(1, wchar_t(a))); changed(); } return 0;
      case WM_KEYDOWN: switch (a) { case VK_ESCAPE: if (v.query().empty()) leave(); else { v.clear(); changed(); } return 0; case VK_BACK: v.erase(); changed(); return 0; case VK_RETURN: enter(); return 0; case VK_LEFT: v.move(-1, 0); changed(); return 0; case VK_RIGHT: v.move(1, 0); changed(); return 0; case VK_UP: v.move(0, -1); changed(); return 0; case VK_DOWN: v.move(0, 1); changed(); return 0; case VK_PRIOR: v.page(v.page() - 1); changed(); return 0; case VK_NEXT: v.page(v.page() + 1); changed(); return 0; case VK_TAB: v.next_category(GetKeyState(VK_SHIFT) < 0 ? -1 : 1); changed(); return 0; } return {};
      case WM_CLOSE: leave(); return 0;
    } return {};
  }
};
}  // namespace
int run_launcher(const RunOptions& o) {
  HANDLE one = CreateMutexW(nullptr, FALSE, (L"Local\\DL-lansator" + std::wstring(o.demo.empty() ? L"" : L"-demo")).c_str()); if (GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(one); return 0; }
  (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); { Launcher l(o); MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); } } CloseHandle(one); return 0;
}
