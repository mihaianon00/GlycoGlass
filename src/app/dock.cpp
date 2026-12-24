// SPDX-License-Identifier: GPL-3.0-only
#include "app/dock.h"
#include "app/icon_styles.h"
#include "app/top_bar.h"
#include "core/season.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include <winsock2.h>
#include <ws2tcpip.h>
#include <shellapi.h>
#include <algorithm>
#include <atomic>
#include <thread>
#pragma comment(lib, "ws2_32")
AppStep app_step(size_t n, bool active, bool fresh) { return !n || fresh ? AppStep::Launch : n == 1 ? active ? AppStep::Hide : AppStep::Show : active ? AppStep::Next : AppStep::Show; }
static void add_pin(Settings& s, Pin p) { for (auto& x : s.bar.pins) if (x.target == p.target) return; if (s.bar.pins.size() < 60) s.bar.pins.push_back(std::move(p)); }
static constexpr wchar_t kBin[] = L"shell:RecycleBinFolder"; static constexpr UINT_PTR kPeek = 1, kBinTimer = 2, kIcons = 6;
static bool ends_with(const std::wstring& s, std::wstring_view e) { return s.size() >= e.size() && CompareStringOrdinal(s.c_str() + s.size() - e.size(), int(e.size()), e.data(), int(e.size()), TRUE) == CSTR_EQUAL; }
static bool is_explorer(const BarApp& a) { return a.id.aumid == kFilesAumid || (a.id.aumid.empty() && ends_with(a.id.exe, L"\\explorer.exe")); }
Dock::Dock(const RunOptions& o, DockEvents e) : opt_(o), store_(o.dir / L"iconite"), ev_(std::move(e)), taskbar_(o.demo.empty() ? 1 : 2),
  bar_({[this](Cell c, bool f) { click(c, f); }, [this](Cell c, POINT p) { cell_menu(c, p); }, [this](POINT p) { bar_menu(p); }, [this](BarItem i, int k) { item(i, k); },
    [this](int a, int b) { if (editing_) return; auto from = apps_[size_t(a)].target, to = apps_[size_t(b)].target; ev_.change([=](Settings& s) { auto& p = s.bar.pins; auto f = std::find_if(p.begin(), p.end(), [&](auto& x) { return x.target == from; }), t = std::find_if(p.begin(), p.end(), [&](auto& x) { return x.target == to; }); if (f == p.end() || t == p.end()) return; if (f < t) std::rotate(f, f + 1, t + 1); else std::rotate(t, f, f + 1); }); },
    [this](int a) { if (editing_) return; auto from = apps_[size_t(a)].target; ev_.change([=](Settings& s) { std::erase_if(s.bar.pins, [&](auto& x) { return x.target == from; }); }); },
    [this](int a, std::vector<std::wstring> f) { if (a >= 0) { for (auto& x : f) start_app(apps_[size_t(a)].target, x); return; } if (editing_) return; ev_.change([f](Settings& s) { for (auto& x : f) add_pin(s, {std::filesystem::path(x).stem().wstring(), x}); }); },
    [this](int a, POINT p) { if (a >= 0 && size_t(a) < apps_.size() && set_.bar.previews && !menu_.is_open() && !apps_[size_t(a)].windows.empty()) { KillTimer(sink_.hwnd(), 3); preview_.open(apps_[size_t(a)].windows, apps_[size_t(a)].name, p, theme_of(set_), set_.bar.side); } else if (preview_.is_open()) SetTimer(sink_.hwnd(), 3, 200, nullptr); }, [this](bool v) { if (ev_.bars) ev_.bars(v); }}),
  preview_({[this](HWND h) { bar_.hold(false); show_window(h); }, [this](HWND h) { bar_.hold(false); PostMessageW(h, WM_CLOSE, 0, 0); }, [this](bool on) { bar_.hold(on); if (on) KillTimer(sink_.hwnd(), 3); else SetTimer(sink_.hwnd(), 3, 250, nullptr); }}) {
  sink_.create(L"", WS_EX_NOACTIVATE, {0, 0, 1, 1}, [this](HWND, UINT m, WPARAM w, LPARAM l) { return msg(m, w, l); }); watch_ = std::make_unique<DesktopWatch>([this] { windows(); }, [this] { if (!peeking_ && !closing_) tray(); }, [this] { if (!closing_) around(); });
}
Dock::~Dock() { close(); }
void Dock::close() { if (std::exchange(closing_, true)) return; preview_.close(); menu_.close(); taskbar_.restore(); watch_.reset(); sink_.destroy(); for (auto h : helpers_) CloseHandle(h); helpers_.clear(); }
void Dock::tray() {  // bara Windows: ascunsă numai cât avem noi bara pe ecran
  bool may = opt_.demo.empty() || opt_.taskbar; if (!may || !set_.bar.on || !set_.bar.hide_taskbar) { taskbar_.restore(); return; } taskbar_.hide(area(set_));
}
RectI Dock::area(const Settings& s) {  // locul liber al temei, cu bara Windows ascunsă; cunoscut și înainte să fie ascunsă, ca panourile să nu se mute după pornire
  auto m = monitor_at({0, 0}); if (!s.bar.on || !s.bar.hide_taskbar) return work_area_at({0, 0}); if (TopBar::reserves(s)) m = without_bar(BarSide::Top, m, int(kTopH * scale_at({0, 0}))); if (s.bar.hide == BarHide::Never) m = without_bar(s.bar.side, m, int((kBarH + BarWindow::margin(s) + 6) * scale_at({0, 0}))); return m;
}
void Dock::set(const Settings& s, bool editing) {
  bool pins = s.bar.pins != set_.bar.pins || !shown_once_, first = !shown_once_; set_ = s; editing_ = editing; shown_once_ = true; tray(); bar_.set(s, taskbar_.hidden_by_us());
  int px = icon_step(int(s.bar.icon * (s.bar.magnify ? 1.42f : 1.05f) * scale_at({0, 0}) + .5f)); if (px != icon_px_) { icon_px_ = px; asked_.clear(); } auto dress_as = theme_of(s).id + colors_of(s) + char('0' + int(icon_style(s, theme_of(s)))); if (dress_as != dressed_) { dressed_ = dress_as; asked_.clear(); icons_.clear(); }
  if (pins) { pins_.clear(); for (auto& p : s.bar.pins) { auto i = ids_.find(p.target); if (i == ids_.end()) i = ids_.emplace(p.target, p.target == kBin ? AppId{} : identify(p.target)).first; pins_.push_back({p, i->second}); } }
  if (first) watch_->refresh(); else windows(); if (first) { bar_.intro(); check_assistant(); }
}
bool Dock::badges() { bool any = false; auto m = notices_ && set_.bar.notices && !set_.bar.discreet ? count_by_app(*notices_) : std::map<std::wstring, int>{}; for (auto& a : apps_) { auto i = m.find(a.id.aumid); int n = i == m.end() || a.active ? 0 : i->second; any |= n != a.badge; a.badge = n; } return any; }  // programul din față nu mai are nevoie de număr
void Dock::live(const Live& l) { if (l.notices != notices_) { notices_ = l.notices; if (badges()) bar_.apps(apps_, &icons_); } auto x = l; x.assistant_ok = assistant_ok_; bar_.update(x); if (bar_.shown() && set_.assistant.on && int64_t(GetTickCount64()) - asked_at_ > 30'000) check_assistant(); }
void Dock::display_changed() { tray(); bar_.background_changed(); watch_->refresh(); }
void Dock::windows() { if (closing_) return; rebuild(); around(); }
void Dock::around() { bool hid = watch_->covered(bar_.rect()); if (set_.top.on && set_.top.along) { auto m = monitor_at({0, 0}); hid = hid || watch_->covered({m.x, m.y, m.w, int(kTopH * scale_at({0, 0}))}); }  // barele merg împreună: o fereastră peste una le ascunde pe amândouă
  bar_.around(hid, watch_->full_screen() || peeking_); if (ev_.windows) ev_.windows(); }
void Dock::rebuild() { if (!set_.bar.on) return; apps_ = merge_apps(pins_, watch_->windows(), watch_->front(), set_.bar.running, apps_); for (auto& a : apps_) if (a.name.empty()) { auto [i, fresh] = names_.try_emplace(icon_key(a)); if (fresh) { wchar_t b[200] = L""; if (!a.windows.empty()) GetWindowTextW(a.windows[0], b, 200); i->second = app_name(a.id, b); } a.name = i->second; } if (set_.look.tiles) for (auto& a : apps_) if (is_explorer(a)) a.name = ro::kFilesApp; for (auto& a : apps_) if (a.active) { auto k = icon_key(a); if (k == front_key_) break; front_key_ = k; if (ev_.used && a.target != kBin) ev_.used(a.name, a.id.aumid.empty() ? a.target.empty() ? pin_target(a.id) : a.target : L"shell:AppsFolder\\" + a.id.aumid); break; } badges(); load_icons(); bar_.apps(apps_, &icons_); }
std::string Dock::own_for(const BarApp& a) const {  // ce ține de Windows primește desenul nostru
  if (!set_.look.tiles) return {}; if (a.target == kBin) return "cos"; if (is_explorer(a)) return tinted("fisiere", theme_of(set_).id); if (a.id.aumid.starts_with(L"windows.immersivecontrolpanel_")) return "setari"; return {};
}
Picture Dock::dress(const std::wstring&, Picture p) const { auto t = theme_of(set_); return style_icon(p, icon_style(set_, t), icon_px_, t); }
void Dock::load_icons() {
  std::vector<IconWant> v; for (auto& a : apps_) { auto k = icon_key(a); if (!asked_.emplace(k, true).second) continue; if (auto o = own_for(a); !o.empty()) { icons_[k] = own_icon_as(o, icon_style(set_, theme_of(set_)), theme_of(set_)); continue; } auto t = !a.target.empty() ? a.target : pin_target(a.id); if (auto p = store_.get(k, a.id.exe, icon_px_); !p.empty()) { icons_[k] = dress(k, std::move(p)); continue; } v.push_back({k, t}); wait_[k] = a.id.exe; } if (v.empty()) return;
  if (HANDLE h = ask_icons(store_, icon_px_, v)) helpers_.push_back(h); SetTimer(sink_.hwnd(), kIcons, 200, nullptr);
}
void Dock::take_icons() {  // ia din depozit ce a adus ajutorul; ce nu are iconiță în Windows o dă fereastra ei
  std::erase_if(helpers_, [](HANDLE h) { if (WaitForSingleObject(h, 0) == WAIT_TIMEOUT) return false; CloseHandle(h); return true; }); bool last = helpers_.empty(), any = false;
  for (auto i = wait_.begin(); i != wait_.end();) { auto p = store_.get(i->first, i->second, icon_px_); if (p.empty() && last) for (auto& a : apps_) if (!a.windows.empty() && icon_key(a) == i->first) p = app_icon(L"", a.windows[0], icon_px_); if (p.empty() && !last) { ++i; continue; } if (!p.empty()) { icons_[i->first] = dress(i->first, std::move(p)); any = true; } i = wait_.erase(i); }
  if (last) { KillTimer(sink_.hwnd(), kIcons); store_.tidy(); } if (any) bar_.redraw();
}
std::optional<LRESULT> Dock::msg(UINT m, WPARAM w, LPARAM) {
  if (m == kAlive) { assistant_ok_ = w != 0; return 0; }
  if (m == WM_TIMER && w == kPeek) { peek(); return 0; } if (m == WM_TIMER && w == 3) { KillTimer(sink_.hwnd(), 3); if (!preview_.under_mouse()) { preview_.close(); bar_.hold(menu_.is_open()); } return 0; }
  if (m == WM_TIMER && w == kIcons) { take_icons(); return 0; } return {};
}
void Dock::peek() {  // arată bara Windows (pentru iconițele de lângă ceas), apoi o ascunde singură
  if (!peeking_) { if (!taskbar_.hidden_by_us()) return; peeking_ = true; away_ = 0; bar_.around(false, true); taskbar_.peek(true); if (ev_.windows) ev_.windows(); SetTimer(sink_.hwnd(), kPeek, 300, nullptr); return; }
  POINT p; RECT r{}; GetCursorPos(&p); GetWindowRect(taskbar_.hwnd(), &r); InflateRect(&r, 0, 60); wchar_t c[64] = L""; GetClassNameW(GetForegroundWindow(), c, 64); std::wstring k = c; bool busy = PtInRect(&r, p) || k == L"TopLevelWindowForOverflowXamlIsland" || k == L"Windows.UI.Core.CoreWindow" || k == L"NotifyIconOverflowWindow" || k == L"#32768"; away_ = busy ? 0 : away_ + 1;
  if (away_ >= 6) { KillTimer(sink_.hwnd(), kPeek); peeking_ = false; taskbar_.peek(false); tray(); windows(); }
}
void Dock::start(const std::wstring& t) { for (auto& a : apps_) if (a.target == t && !a.windows.empty()) { show_window(a.windows.front()); return; } if (t.ends_with(kFilesAumid) && ev_.files) { ev_.files(L""); return; } start_app(t); }
bool Dock::open_uri(const wchar_t* u) { return INT_PTR(ShellExecuteW(nullptr, L"open", u, nullptr, nullptr, SW_SHOWNORMAL)) > 32; }
void Dock::open_assistant() { if (set_.assistant.on && ev_.assistant) ev_.assistant(); }
void Dock::check_assistant() {  // numai o atingere pe acest laptop: răspunde sau nu
  asked_at_ = int64_t(GetTickCount64()); if (!set_.assistant.on) return; if (set_.assistant.by != AskBy::Page) { assistant_ok_ = true; return; } if (!local_address(set_.assistant.url)) return; auto u = set_.assistant.url; int port = 80; if (auto a = u.find("://"); a != u.npos) { auto host = u.substr(a + 3); host = host.substr(0, host.find('/')); if (auto c = host.rfind(':'); c != host.npos && host.back() != ']') port = atoi(host.c_str() + c + 1); }
  std::thread([h = sink_.hwnd(), port] { WSADATA d; bool ok = false; if (WSAStartup(0x202, &d) == 0) { SOCKET s = socket(AF_INET, SOCK_STREAM, 0); u_long nb = 1; ioctlsocket(s, long(FIONBIO), &nb); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(u_short(port)); a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); connect(s, reinterpret_cast<sockaddr*>(&a), sizeof a); fd_set w; FD_ZERO(&w); FD_SET(s, &w); timeval t{0, 700'000}; ok = select(0, nullptr, &w, nullptr, &t) == 1; closesocket(s); WSACleanup(); } PostMessageW(h, kAlive, ok, 0); }).detach();
}
void Dock::start_app(const std::wstring& t, const std::wstring& f, int pin) {
  if (t.empty() || launch_app(t, f)) return; auto name = pin >= 0 ? apps_[size_t(pin)].name : t; if (pin < 0 || editing_) { MessageBoxW(sink_.hwnd(), (name + ro::kCantStart).c_str(), L"", MB_ICONINFORMATION | MB_SETFOREGROUND); return; }
  if (MessageBoxW(sink_.hwnd(), (name + ro::kCantStartRemove).c_str(), L"", MB_YESNO | MB_ICONQUESTION | MB_SETFOREGROUND) == IDYES) ev_.change([t](Settings& s) { std::erase_if(s.bar.pins, [&](auto& p) { return p.target == t; }); });
}
void Dock::click(Cell c, bool fresh) {
  preview_.close(); switch (c.kind) {
    case CellKind::Start: if (ev_.launcher) ev_.launcher(); return;
    case CellKind::Tray: peek(); return; case CellKind::Assistant: open_assistant(); return; case CellKind::Hud: if (ev_.hud) ev_.hud(); return; case CellKind::Control: { auto r = bar_.cell_rect(CellKind::Control); ev_.control(bar_.inner({r.x + r.w / 2, r.y + r.h / 2})); return; }
    case CellKind::App: { auto a = apps_[size_t(c.app)]; auto& w = a.windows; switch (app_step(w.size(), a.active, fresh)) { case AppStep::Launch: if (is_explorer(a) && ev_.files) { ev_.files(L""); return; } start_app(a.target.empty() ? pin_target(a.id) : a.target, L"", a.pinned ? c.app : -1); return; case AppStep::Show: show_window(w.front()); return; case AppStep::Hide: ShowWindowAsync(w.front(), SW_MINIMIZE); return; case AppStep::Next: show_window(w.back()); return; } } }
}
void Dock::pop(POINT p, std::vector<MenuRow> r) { bar_.hold(true); open_menu(menu_, p, theme_of(set_), std::move(r), [this] { bar_.hold(false); }, set_.bar.side); }
void Dock::cell_menu(Cell c, POINT p) {
  preview_.close(); if (c.kind == CellKind::Start) { pop(p, {{ro::kStart, [this] { if (ev_.launcher) ev_.launcher(); }, 0xE80A}, {ro::kWinStart, [] { INPUT k[2]{}; k[0].type = k[1].type = INPUT_KEYBOARD; k[0].ki.wVk = k[1].ki.wVk = VK_LWIN; k[1].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(2, k, sizeof(INPUT)); }, 0xE7F4}}); return; } if (c.kind != CellKind::App) { bar_menu(p); return; } auto a = apps_[size_t(c.app)]; std::vector<MenuRow> r; bool bin = a.target == kBin; auto t = a.target.empty() ? pin_target(a.id) : a.target; r.push_back({a.name, nullptr});
  for (size_t i = 0; i < a.windows.size() && i < 8; ++i) { HWND h = a.windows[i]; wchar_t b[200] = L""; GetWindowTextW(h, b, 200); r.push_back({b, [h] { show_window(h); }, 0xE737}); } if (!a.windows.empty()) r.push_back({L"", nullptr, 0, false, true});
  r.push_back({a.windows.empty() ? ro::kOpenApp : ro::kNewWindow, [this, t, n = a.pinned ? c.app : -1, ours = is_explorer(a) && ev_.files] { if (ours) ev_.files(L""); else start_app(t, L"", n); }, 0xE8A7}); if (is_explorer(a)) r.push_back({ro::kWinFiles, [this, t] { start_app(t, L"", -1); }, 0xEC50}); if (bin) r.push_back({ro::kEmptyBin, [this] { SHEmptyRecycleBinW(sink_.hwnd(), nullptr, 0); }, 0xE74D});  // Windows întreabă el înainte
  if (a.pinned) r.push_back({ro::kUnpin, [this, t] { ev_.change([t](Settings& s) { std::erase_if(s.bar.pins, [&](auto& x) { return x.target == t; }); }); }, 0xE77A}); else if (!t.empty()) r.push_back({ro::kPin, [this, t, n = a.name] { ev_.change([=](Settings& s) { add_pin(s, {n, t}); }); }, 0xE718});
  if (!a.windows.empty()) { r.push_back({L"", nullptr, 0, false, true}); r.push_back({a.windows.size() > 1 ? ro::kCloseAll : ro::kCloseWindow, [w = a.windows] { for (auto h : w) PostMessageW(h, WM_CLOSE, 0, 0); }, 0xE8BB, false, false, true}); } if (editing_) { std::erase_if(r, [](auto& x) { return x.text == ro::kPin || x.text == ro::kUnpin; }); } pop(p, std::move(r));
}
void Dock::bar_menu(POINT p) {
  std::vector<MenuRow> r; if (!editing_) { r.push_back({ro::kEditBar, [this] { ev_.edit(); }, 0xE70F}); if (ev_.gallery) r.push_back({ro::kPickTheme, ev_.gallery, 0xE790}); if (ev_.to_windows) r.push_back({ro::kToWindows, ev_.to_windows, 0xE7F4}); } r.push_back({ro::kTrayShow, [this] { peek(); }, 0xE70E}); if (!taskbar_.hidden_by_us()) r.pop_back(); if (!editing_) r.push_back({ro::kHideFigures, [this] { ev_.change([](Settings& s) { s.bar.discreet ^= true; }); }, 0xE7B3, set_.bar.discreet}); r.push_back({ro::kTaskManager, [] { launch_app(L"taskmgr.exe"); }, 0xE9D9}); r.push_back({ro::kWinSettings, [] { open_uri(L"ms-settings:"); }, 0xE713});
  r.push_back({L"", nullptr, 0, false, true}); r.push_back({ro::kExit, [this] { ev_.quit(); }, 0xE711, false, false, true}); pop(p, std::move(r));
}
void Dock::item(BarItem i, int part) {
  POINT c; GetCursorPos(&c); switch (i) {
    case BarItem::Music: if (part >= 0) ev_.media(part); return; case BarItem::Timer: ev_.timer(); return; case BarItem::Clock: ev_.notch_today(); return; case BarItem::Volume: case BarItem::Battery: ev_.control(bar_.inner(c)); return;
    case BarItem::System: launch_app(L"taskmgr.exe"); return; case BarItem::Disk: launch_app(L"shell:MyComputerFolder"); return; default: ev_.glucose(bar_.inner(c)); return; }
}
