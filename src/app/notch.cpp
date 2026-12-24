// SPDX-License-Identifier: GPL-3.0-only
#include "app/notch.h"
#include "app/notch_skin.h"
#include "app/stats_row.h"
#include "core/safely.h"
#include "core/season.h"
#include "app/icon_store.h"
#include "core/strings_ro.h"
#include "ui/drop.h"
#include <shellapi.h>
#include <algorithm>
#include <cmath>
#include <thread>
static constexpr UINT kFile = WM_APP + 1; static constexpr UINT_PTR kFrame = 1, kEnter = 2, kLeave = 3, kMsg = 4, kClip = 5, kTrim = 6; static constexpr int kSteps = 11;
std::optional<std::wstring> read_clipboard(HWND h, bool& busy) {
  busy = false; if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) return {}; if (!OpenClipboard(h)) { busy = true; return {}; } std::vector<std::wstring> f; std::optional<unsigned> ok; for (UINT k = 0; (k = EnumClipboardFormats(k)) != 0;) { wchar_t n[200]; if (GetClipboardFormatNameW(k, n, 200) <= 0) continue; f.push_back(n); if (f.back() == L"CanIncludeInClipboardHistory") if (HANDLE g = GetClipboardData(k)) if (auto* p = static_cast<DWORD*>(GlobalLock(g))) { if (GlobalSize(g) >= 4) ok = *p; GlobalUnlock(g); } }
  std::optional<std::wstring> r; if (!clip_private(f, ok)) if (HANDLE g = GetClipboardData(CF_UNICODETEXT)) if (auto* p = static_cast<const wchar_t*>(GlobalLock(g))) { size_t max = GlobalSize(g) / 2; r = std::wstring(p, wcsnlen(p, max)); GlobalUnlock(g); } CloseClipboard(); return r;
}
bool write_clipboard(HWND h, const std::wstring& s) { if (!OpenClipboard(h)) return false; EmptyClipboard(); HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * 2); bool ok = false; if (g) { if (void* p = GlobalLock(g)) { memcpy(p, s.c_str(), (s.size() + 1) * 2); GlobalUnlock(g); ok = SetClipboardData(CF_UNICODETEXT, g) != nullptr; } if (!ok) GlobalFree(g); } CloseClipboard(); return ok; }
Notch::Notch(const RunOptions& o, NotchActions a) : opt_(o), a_(std::move(a)), shelf_(o.dir / L"raft.json") {
  live_.snap = &none_; sink_.create(L"", WS_EX_NOACTIVATE, {0, 0, 1, 1}, [this](HWND, UINT m, WPARAM w, LPARAM l) { return msg(m, w, l); }); shelf_.load();
  auto again = [this] { p_.refresh(); }; a_.refresh = again; a_.copy = [this](int i) { copy(i); }; a_.forget = [this](int i) { clips_.remove(size_t(i)); }; a_.clear_clips = [this] { clips_.clear(); }; a_.take_off = [this](int i) { shelf_.remove(size_t(i)); }; a_.clear_shelf = [this] { shelf_.clear(); };
  a_.open_file = [this](int i) { if (size_t(i) >= shelf_.items().size()) return; auto f = shelf_.items()[size_t(i)]; if (!st_.pinned) close(); if (!launch_app(f)) message(std::filesystem::path(f).filename().wstring() + L" " + ro::kMissing); }; a_.drag_file = [this](size_t i) { if (i < shelf_.items().size()) { drag_out(p_.hwnd(), {shelf_.items()[i]}); hover(p_.is_open() && inside_); } };
  if (opt_.mock()) for (auto t : {T(L"Lista pentru cumpărături", L"Shopping list"), L"#23D3C0", T(L"Întâlnire joi la ora 10", L"Meeting Thursday at 10"), T(L"https://exemplu.ro/vremea", L"https://exemplu.ro/weather")}) clips_.add(t); icons();
}
Notch::~Notch() { if (listening_) RemoveClipboardFormatListener(sink_.hwnd()); stop_drops(p_.hwnd()); p_.close(); }
void Notch::copy(int i) { if (size_t(i) >= clips_.items().size()) return; auto t = clips_.items()[size_t(i)].text; if (!opt_.mock() && !write_clipboard(sink_.hwnd(), t)) return; if (!st_.pinned) { close(); message(ro::kCopiedAgain); } }
RectI Notch::place(SIZE z) const { auto m = monitor_at({0, 0}); float s = scale_at({0, 0}); int w = std::min(int(z.cx * s), m.w), h = int(z.cy * s); return {m.x + (m.w - w) / 2, m.y, w, h}; }
RectI Notch::rect() const { return place(notch_size(NotchShape::Full, data(), L"")); }
void Notch::set(const Settings& s) {
  set_ = s; rules_.on = s.notch.on; rules_.over = s.notch.over; if (!s.notch.on) rules_.open = false; bool want = s.notch.on && s.notch.clipboard && !opt_.mock(); if (want != listening_) { if (want) listening_ = AddClipboardFormatListener(sink_.hwnd()); else { RemoveClipboardFormatListener(sink_.hwnd()); listening_ = false; clips_.clear(); } }
  live_.hidden = s.bar.discreet; if (auto k = theme_of(s).id; k != dressed_) { dressed_ = k; if (p_.is_open()) { KillTimer(sink_.hwnd(), kFrame); moving_ = false; pic_ = {}; stop_drops(p_.hwnd()); p_.close(); shape_ = NotchShape::Hidden; to_ = {}; } }  // altă temă, altă haină
  SetWindowDisplayAffinity(p_.hwnd(), s.bar.discreet ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE); sig_.clear(); decide();
}
void Notch::live(const Live& l) {
  live_ = l; if (!live_.snap) live_.snap = &none_; live_.hidden = set_.bar.discreet && !inside_; if (moving_ || !p_.is_open()) { decide(); return; } if (shape_ == NotchShape::Open) { if (!p_.busy()) p_.refresh(); return; }
  auto g = glance(*live_.snap, set_, notch_look(set_), live_.guard_lost, live_.hidden, live_.now); auto& y = live_.sys; auto sig = g.value + g.delta + g.warn + std::format(L"|{}{}{}{}{}{}{}{}{}{}{}", g.color, g.trend, g.struck, y.battery, y.charging, y.volume / 3, y.muted, y.wifi, y.online, live_.media.any, live_.media.playing) + (live_.timer.active() ? countdown(live_.timer.left(live_.now)) : L"") + (set_.notch.clock ? clock_hm(live_.now) : L"") + (notch_stats(set_) ? stat_signature(y, false) : L""); if (sig == sig_) return; sig_ = sig; decide(); if (!moving_) p_.refresh();
}
void Notch::around(bool c, bool f, bool a) { if (c == rules_.covered && f == rules_.full_screen && a == rules_.alarm) return; rules_.covered = c; rules_.full_screen = f; rules_.alarm = a; if (f || a) rules_.open = false; decide(); }
void Notch::open(NotchTab t) { if (!rules_.on) return; st_.tab = t; st_.month = 0; msg_.clear(); rules_.open = true; if (a_.opened) a_.opened(); decide(); if (!inside_) SetTimer(sink_.hwnd(), kLeave, 4000, nullptr); p_.refresh(); }
void Notch::toggle(NotchTab t) { if (rules_.open && st_.tab == t) close(); else open(t); }
void Notch::close() { rules_.open = false; st_.pinned = false; decide(); }
void Notch::message(const std::wstring& m) { msg_ = m; SetTimer(sink_.hwnd(), kMsg, 6000, nullptr); sig_.clear(); decide(); }
void Notch::display_changed() { sig_.clear(); to_ = {}; decide(); }
void Notch::brightness(int v) { st_.brightness = v; if (shape_ == NotchShape::Open && !p_.busy()) p_.refresh(); }
void Notch::hover(bool in) { inside_ = in; if (set_.bar.discreet) { live_.hidden = !in; sig_.clear(); } KillTimer(sink_.hwnd(), kEnter); KillTimer(sink_.hwnd(), kLeave); if (in) { if (!rules_.open && set_.notch.hover) SetTimer(sink_.hwnd(), kEnter, 170, nullptr); } else if (rules_.open) SetTimer(sink_.hwnd(), kLeave, 420, nullptr); }
void Notch::build(Ui& u) {
  if (moving_) { float r = std::min(28.f, u.c.h() / 2), W = u.c.w(); draw_notch_body(u.c, u.t, r); float k = float(step_) / kSteps; if (!opening_) k = 1 - k; if (!pic_.empty()) u.c.picture(pic_.data(), pic_size_.cx, pic_size_.cy, {(W - kNotchW) / 2, 0, kNotchW, float(pic_size_.cy) / u.c.scale()}, std::clamp(k * 1.5f - .5f, 0.f, 1.f)); return; }
  if (shape_ == NotchShape::Open) { build_notch(u, data(), st_, a_); return; } draw_notch_closed(u, shape_, data(), msg_); u.area({0, 0, u.c.w(), u.c.h()}, ro::kOpenNotch, [this] { msg_.clear(); open(st_.tab); });
}
std::vector<uint32_t> Notch::picture(NotchShape s) { if (s != NotchShape::Open) return {}; auto r = place(notch_size(s, data(), L"")); auto th = notch_look(set_); Canvas c(r.w, r.h, scale_at({0, 0}), th.font); Ui u(c, th); build_notch(u, data(), st_, a_); pic_size_ = {r.w, r.h}; return c.pixels(); }
void Notch::decide() {
  auto rule = rules_; if (!msg_.empty() && !rule.alarm) { rule.on = true; if (!rule.open && rule.shape() == NotchShape::Hidden && !rule.full_screen) rule.covered = false; } auto want = rule.shape(); if (!set_.notch.on && msg_.empty()) want = NotchShape::Hidden;
  if (want == NotchShape::Hidden) { KillTimer(sink_.hwnd(), kFrame); moving_ = false; pic_ = {}; inside_ = false; if (p_.is_open()) { stop_drops(p_.hwnd()); p_.close(); } shape_ = want; to_ = {}; return; }  // dispare imediat: alarma sau filmul au întâietate
  auto z = notch_size(want, data(), msg_); if (p_.is_open() && want == shape_ && z.cx == to_.cx && z.cy == to_.cy) return; bool grow = want == NotchShape::Open && shape_ != NotchShape::Open, shrink = shape_ == NotchShape::Open && want != NotchShape::Open;
  if (!p_.is_open()) {
    Panel::Opt o; o.movable = o.focus = false; o.hover = [this](bool in) { hover(in); }; o.wheel = [this](int d) { if (shape_ == NotchShape::Open && st_.tab == NotchTab::Copied) { st_.scroll += d > 0 ? -1 : 1; p_.refresh(); } else if (live_.sys.volume >= 0) a_.volume(std::clamp(live_.sys.volume + (d > 0 ? 2 : -2), 0, 100)); }; o.right = [this](POINT) { a_.style(); }; auto start = want == NotchShape::Open ? NotchShape::Full : want; shape_ = start; to_ = notch_size(start, data(), msg_); moving_ = false;
    p_.open(L"Notch", place(to_), scale_at({0, 0}), notch_look(set_), std::vector<uint32_t>(1, 0), [this](Ui& u) { build(u); }, nullptr, o); if (set_.bar.discreet) SetWindowDisplayAffinity(p_.hwnd(), WDA_EXCLUDEFROMCAPTURE);
    accept_drops(p_.hwnd(), {[this](POINT) { inside_ = true; KillTimer(sink_.hwnd(), kLeave); if (!rules_.open || st_.tab != NotchTab::Shelf) { auto& t = set_.notch.tabs; if (std::find(t.begin(), t.end(), NotchTab::Shelf) != t.end()) open(NotchTab::Shelf); } return true; }, [this] { hover(false); }, [this](POINT, std::vector<std::wstring> f) { shelf_.add(f); icons(); p_.refresh(); }}); if (start == want) return; }
  from_ = to_; to_ = z; shape_ = want; opening_ = grow; if (grow || shrink) { if (grow || pic_.empty()) pic_ = picture(NotchShape::Open); } else pic_ = {}; step_ = 0; moving_ = true; SetTimer(sink_.hwnd(), kFrame, 15, nullptr);
  if (want == NotchShape::Open) SetWindowPos(p_.hwnd(), HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}
void Notch::frame() {
  if (!p_.is_open() || !moving_) { KillTimer(sink_.hwnd(), kFrame); return; } ++step_; float k = std::min(1.f, float(step_) / kSteps), e = 1 - std::pow(1 - k, 3.f); SIZE z{LONG(from_.cx + (to_.cx - from_.cx) * e), LONG(from_.cy + (to_.cy - from_.cy) * e)}; if (step_ >= kSteps) { KillTimer(sink_.hwnd(), kFrame); moving_ = false; pic_ = {}; z = to_; if (shape_ != NotchShape::Open) SetTimer(sink_.hwnd(), kTrim, 1500, nullptr); } p_.place(place(z), std::vector<uint32_t>(1, 0));
}
void Notch::clipboard() { bool busy; auto t = read_clipboard(sink_.hwnd(), busy); if (busy && ++tries_ < 6) { SetTimer(sink_.hwnd(), kClip, 80, nullptr); return; } tries_ = 0; if (t && clips_.add(std::move(*t)) && shape_ == NotchShape::Open && !moving_) p_.refresh(); }
struct FileIcon { std::wstring key; Picture p; };
void Notch::icons() { std::vector<std::wstring> v; for (auto& f : shelf_.items()) if (!files_.contains(f)) { files_[f] = {}; v.push_back(f); } if (v.empty()) return; std::thread([v, h = sink_.hwnd()] { (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); for (auto& f : v) safely([f, h] { auto* r = new FileIcon{f, app_icon(f, nullptr, 96)}; if (!PostMessageW(h, kFile, 0, LPARAM(r))) delete r; }); CoUninitialize(); }).detach(); }
std::optional<LRESULT> Notch::msg(UINT m, WPARAM w, LPARAM l) {
  if (m == WM_CLIPBOARDUPDATE) { tries_ = 0; clipboard(); return 0; } if (m == kFile) { std::unique_ptr<FileIcon> r(reinterpret_cast<FileIcon*>(l)); files_[r->key] = std::move(r->p); if (shape_ == NotchShape::Open && !moving_) p_.refresh(); return 0; }
  if (m != WM_TIMER) return {}; if (w == kFrame) frame(); else { KillTimer(sink_.hwnd(), w); if (w == kEnter) { if (inside_ && !rules_.open) open(st_.tab); } else if (w == kLeave) { if (p_.busy()) SetTimer(sink_.hwnd(), kLeave, 420, nullptr); else if (!inside_ && !st_.pinned) close(); } else if (w == kMsg) { msg_.clear(); sig_.clear(); decide(); if (p_.is_open() && !moving_) p_.refresh(); } else if (w == kClip) clipboard(); else if (w == kTrim && shape_ != NotchShape::Open) give_back_memory(); } return 0;
}
