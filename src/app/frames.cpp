// SPDX-License-Identifier: GPL-3.0-only
#include "app/frames.h"
#include "ui/palette.h"
#include "core/safely.h"
#include "app/apps.h"
#include "app/desktop_watch.h"
#include <dwmapi.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <format>
#include <thread>
Frames* Frames::self_ = nullptr;
int dots_in(int w, float s) { float one = 46 * s; for (int n = 3; n > 0; --n) if (w > one * (float(n) - .35f) && w < one * (float(n) + .42f)) return n; return 0; }
int dot_at(float x, float w, int n) { return n < 1 || w <= 0 || x < 0 || x >= w ? -1 : std::min(n - 1, int(x / w * float(n))); }
int dot_kind(int n, int i) { return n == 2 && i == 0 ? 0 : 3 - n + i; }
static DWORD rank_of(HANDLE p) { HANDLE t = nullptr; if (!OpenProcessToken(p, TOKEN_QUERY, &t)) return ~0u; BYTE b[96]; DWORD n = 0, r = ~0u; if (GetTokenInformation(t, TokenIntegrityLevel, b, sizeof b, &n)) { PSID id = reinterpret_cast<TOKEN_MANDATORY_LABEL*>(b)->Label.Sid; r = *GetSidSubAuthority(id, DWORD(*GetSidSubAuthorityCount(id) - 1)); } CloseHandle(t); return r; }
static bool reachable(HWND h) { DWORD pid = 0; GetWindowThreadProcessId(h, &pid); HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!p) return false; DWORD a = rank_of(p), b = rank_of(GetCurrentProcess()); CloseHandle(p); return a != ~0u && a <= b; }  // un program pornit ca administrator nu ne ascultă: acolo apăsarea trece la butonul lui
bool wants_dots(const FrameFacts& f) { return f.visible && f.caption && (f.menu || f.own) && !f.tool && !f.ours && !f.small && !f.full; }
Frames::Frames() { self_ = this; } Frames::~Frames() { stop(); if (later_) KillTimer(nullptr, later_); self_ = nullptr; }
static COLORREF bgr(uint32_t rgb) { rgb = toned_rgb(rgb & 0xFFFFFF); return RGB(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255); }
static uint32_t plate(const Theme& t) { return t.tint > 0 ? t.glass : 0x101C2A; }
void Frames::paint(HWND h, bool on) {  // rama: culoarea temei sau, la oprire, cea a Windows
  COLORREF none = 0xFFFFFFFF, bar = on ? bgr(plate(t_)) : none, ink = on ? bgr(t_.ink >> 8) : none, edge = on ? bgr((t_.neon ? t_.accent : t_.mark) >> 8) : none; DwmSetWindowAttribute(h, 35, &bar, sizeof bar); DwmSetWindowAttribute(h, 36, &ink, sizeof ink); DwmSetWindowAttribute(h, 34, &edge, sizeof edge);
}
void Frames::set(const Settings& s, const Theme& t) {
  bool look = t.id != t_.id; t_ = t; bool tint = s.others.tint, was = o_.tint; o_ = s.others; if ((!tint && was) || look) { for (auto h : done_) if (IsWindow(h)) paint(h, tint); if (!tint) done_.clear(); }
  if (o_.dots && hooks_.empty()) for (auto [a, b] : {std::pair<DWORD, DWORD>{EVENT_SYSTEM_MOVESIZESTART, EVENT_SYSTEM_MOVESIZEEND}, {EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE}, {EVENT_SYSTEM_MINIMIZESTART, EVENT_SYSTEM_MINIMIZESTART}}) hooks_.push_back(SetWinEventHook(a, b, nullptr, event, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS));
  if (!o_.dots) { for (auto h : hooks_) UnhookWinEvent(h); hooks_.clear(); v_.clear(); } if (look) for (auto& [h, x] : v_) x->drawn.clear(); place();
}
void Frames::stop() { for (auto h : hooks_) UnhookWinEvent(h); hooks_.clear(); v_.clear(); for (auto h : done_) if (IsWindow(h)) paint(h, false); done_.clear(); front_ = nullptr; }
void Frames::front(HWND f, const std::vector<HWND>& all, bool full) { if (o_.tint && f != front_ && std::find(done_.begin(), done_.end(), f) != done_.end()) paint(f, true); front_ = f; full_ = full;  /* unele programe își pun rama la loc când revin în față */ if (o_.tint) { std::erase_if(done_, [](HWND h) { return !IsWindow(h); }); for (auto h : all) if (std::find(done_.begin(), done_.end(), h) == done_.end()) { paint(h, true); done_.push_back(h); } } if (dragging_ && !(GetAsyncKeyState(VK_LBUTTON) < 0)) dragging_ = false; if (!o_.dots) return;
  constexpr size_t kMost = 24; std::vector<HWND> want; if (f) want.push_back(f); for (auto h : all) if (want.size() < kMost && std::find(want.begin(), want.end(), h) == want.end()) want.push_back(h); std::erase_if(v_, [&](auto& x) { return std::find(want.begin(), want.end(), x.first) == want.end(); }); for (auto h : want) if (auto& x = v_[h]; !x) { x = std::make_unique<One>(); x->h = h; x->reach = reachable(h); x->zoom = IsZoomed(h) != FALSE; x->seen = GetTickCount64(); } place(); }
int Frames::count() const { return int(std::count_if(v_.begin(), v_.end(), [](auto& x) { return x.second->w.hwnd() && IsWindowVisible(x.second->w.hwnd()); })); }
void CALLBACK Frames::event(HWINEVENTHOOK, DWORD e, HWND h, LONG obj, LONG, DWORD, DWORD) { auto* f = self_; if (!f || obj != OBJID_WINDOW || !h) return; auto i = f->v_.find(h); if (i == f->v_.end()) return; auto& x = *i->second; if (e == EVENT_SYSTEM_MOVESIZESTART) { f->dragging_ = h == f->front_; x.w.show(false); return; } if (e == EVENT_SYSTEM_MOVESIZEEND) f->dragging_ = false; if (e == EVENT_SYSTEM_MINIMIZESTART) { x.w.show(false); return; } if (!f->dragging_ || h != f->front_) f->place(x); }
void Frames::act(HWND h, int k) { if (!h || !IsWindow(h)) return; if (!IsWindowEnabled(h)) { MessageBeep(MB_OK); return; }
  if (!(GetWindowLongW(h, GWL_STYLE) & WS_SYSMENU)) { if (k == 2) PostMessageW(h, WM_CLOSE, 0, 0); else ShowWindowAsync(h, k == 0 ? SW_MINIMIZE : IsZoomed(h) ? SW_RESTORE : SW_MAXIMIZE); return; }  // fără meniu de sistem, Windows nu ia în seamă comenzile lui
  PostMessageW(h, WM_SYSCOMMAND, k == 2 ? SC_CLOSE : k == 0 ? SC_MINIMIZE : IsZoomed(h) ? SC_RESTORE : SC_MAXIMIZE, 0); }  // aceleași comenzi pe care le trimit butoanele Windows; programul poate întreba dacă salvează
// Butoanele adevărate: mergem de la dreapta la stânga pe bara de titlu și întrebăm „ce e aici?”, apoi strângem marginile la punct.
Buttons find_buttons(const std::function<int(int, int)>& hit, RectI fr, float s) {
  Buttons b; int right = fr.x + fr.w, y = fr.y + int(16 * s), step = std::max(3, int(5 * s)); if (fr.w < 60 * s || fr.h < 24 * s) return b; auto kind = [](int k) { return k == HTCLOSE ? 2 : k == HTMAXBUTTON ? 1 : k == HTMINBUTTON ? 0 : -1; };
  auto edge = [](int in, int out, auto&& is) { while (std::abs(in - out) > 1) { int m = (in + out) / 2; (is(m) ? in : out) = m; } return in; };  // ultimul loc care încă e al lui
  struct Run { int kind, a, b; }; std::vector<Run> runs; int gap = 0; for (int x = right - 1; x > std::max(fr.x, right - int(260 * s)); x -= step) { int h = hit(x, y); if (h < 0) return {}; int k = kind(h); if (k < 0) { if (!runs.empty() ? ++gap > 3 : x < right - 70 * s) break; continue; } gap = 0; if (runs.empty() || runs.back().kind != k) runs.push_back({k, x, x}); else runs.back().a = x; }
  bool close = std::any_of(runs.begin(), runs.end(), [](auto& q) { return q.kind == 2; }); if (!close || runs.size() > 3) { int x = right - int(170 * s); if (x > fr.x && hit(x, y) == HTCAPTION) { int end = fr.y + int(64 * s); auto is = [&](int q) { return hit(x, q) == HTCAPTION; }; if (!is(end)) b.bottom = edge(y, end, is) + 1 - fr.y; } return b; }
  for (auto q = runs.rbegin(); q != runs.rend(); ++q) { auto is = [&](int x) { return kind(hit(x, y)) == q->kind; }; int a = edge(q->a, q->a - step, is), z = edge(q->b, std::min(q->b + step, right), is) + 1; b.spots.push_back({a - right, z - a, q->kind}); if (q->kind != 2) continue; int mid = (a + z) / 2, end = fr.y + int(72 * s); auto up = [&](int v) { return hit(mid, v) == HTCLOSE; }; b.top = edge(y, fr.y - 1, up) - fr.y; b.bottom = (up(end) ? end : edge(y, end, up)) + 1 - fr.y; }
  b.sure = true; return b;
}
bool old_frame(const Buttons& b, int drawn, int classic) { return drawn > 0 && !b.spots.empty() && std::abs(b.spots.back().w - classic) <= 4; }
std::vector<Spot> drawn_spots(int n, float s) { std::vector<Spot> v; int w = int(46 * s + .5f); for (int i = 0; i < n; ++i) v.push_back({-(n - i) * w, w, dot_kind(n, i)}); return v; }
int spot_at(const std::vector<Spot>& v, int x) { for (size_t i = 0; i < v.size(); ++i) if (x >= v[i].x && x < v[i].x + v[i].w) return int(i); return -1; }
static int hit_test(HWND top, int x, int y, HWND& who) {  // butoanele pot sta într-o fereastră copil (Terminal, Chrome): întâi cea mai de sus, apoi părinții ei
  HWND d = top; for (int i = 0; i < 12; ++i) { POINT p{x, y}; ScreenToClient(d, &p); HWND c = ChildWindowFromPointEx(d, p, CWP_SKIPINVISIBLE); if (!c || c == d) break; d = c; }
  for (;; d = GetAncestor(d, GA_PARENT)) { DWORD_PTR v = 0; if (!d || !SendMessageTimeoutW(d, WM_NCHITTEST, 0, MAKELPARAM(x, y), SMTO_ABORTIFHUNG | SMTO_BLOCK, 40, &v)) return -2; int k = int(LRESULT(v)); bool button = k == HTCLOSE || k == HTMAXBUTTON || k == HTMINBUTTON; if (button) who = d; if (button || d == top) return std::max(k, 0); }
}
bool draws_own_buttons(const wchar_t* c) { for (auto n : {L"Chrome_WidgetWin", L"CASCADIA_HOSTING", L"Qt", L"ApplicationFrameWindow", L"MozillaWindowClass"}) if (!wcsncmp(c, n, wcslen(n))) return true; return false; }
std::optional<Asked> ask_buttons(HWND h, RectI fr, int n, int bottom, float s) {
  bool dead = false; HWND who = nullptr; auto until = GetTickCount64() + 1500; auto hit = [&](int x, int y) { if (dead || GetTickCount64() > until) { dead = true; return -1; } int k = hit_test(h, x, y, who); dead = k < 0; return k; }; wchar_t c[60] = L""; GetClassNameW(h, c, 60);
  // Butoanele desenate de Windows se aprind chiar și la o întrebare. La ele întrebăm numai puțin mai jos de buton: dacă nici acolo nu s-a terminat, programul și le desenează singur, mai înalte.
  if (n && !draws_own_buttons(c)) { int k = hit(fr.x + fr.w - int(23 * s), fr.y + bottom + int(3 * s)); if (dead) return {}; if (k != HTCLOSE) return Asked{{}, true}; }
  auto b = find_buttons(hit, fr, s); if (who) PostMessageW(who, WM_NCMOUSELEAVE, 0, 0); if (dead) return {}; return Asked{std::move(b), false};  // un program blocat nu răspunde: rămâne ce știam
}
void Frames::ask(One& o, RectI fr, int n, int bottom) {  // întrebările merg pe un fir al lor: un program ocupat răspunde greu și nu are voie să ne înghețe barele
  HWND h = o.h; auto t = GetTickCount64(); bool big = IsZoomed(h) != FALSE; if (big != o.zoom) { o.seen = t; o.got_at = 0; o.job.reset(); } o.zoom = big; if (!o.reach) return;
  if (o.job && o.job->done) { if (o.job->got) { o.got = std::move(o.job->got->b); o.plain = o.job->got->plain; } o.job.reset(); } if (o.job || t - o.seen < 900) soon(); if (o.job || (o.got_at && t - o.got_at < (t - o.seen < 1100 ? 100u : 30'000u))) return;  // cât se așază fereastra mai întrebăm de câteva ori, apoi rar
  o.got_at = t; o.job = std::make_shared<Job>(); std::thread([j = o.job, h, fr, n, bottom, s = float(GetDpiForWindow(h)) / 96] { safely([&] { j->got = ask_buttons(h, fr, n, bottom, s); }); j->done = true; }).detach(); soon();
}
void Frames::soon() { if (later_) return; later_ = SetTimer(nullptr, 0, 60, [](HWND, UINT, UINT_PTR id, DWORD) { KillTimer(nullptr, id); if (self_ && self_->later_ == id) { self_->later_ = 0; self_->place(); } }); }
std::optional<LRESULT> Frames::msg(One& o, HWND h, UINT m, WPARAM, LPARAM l) {
  auto at = [&] { return spot_at(o.spots, GET_X_LPARAM(l)); }; switch (m) { case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_CLOSE: return 0; case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, IDC_ARROW)); return TRUE;
    case WM_MOUSEMOVE: { if (!o.in) { o.in = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); } if (int k = at(); k != o.hot) { o.hot = k; place(o); } return 0; } case WM_MOUSELEAVE: o.in = false; o.hot = o.down = -1; place(o); return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: o.down = at(); place(o); return 0; case WM_LBUTTONUP: { int k = at(); bool same = k >= 0 && k == o.down; int what = same ? o.spots[size_t(k)].kind : 0; o.down = -1; place(o); if (same) act(o.h, what); return 0; } } return {};
}
void Frames::place() { if (o_.dots) for (auto& [h, x] : v_) place(*x); }
void Frames::level(One& o) {
  HWND b = o.w.hwnd(); constexpr UINT f = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE; auto top = [](HWND q) { return (GetWindowLongW(q, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0; }; if (o.h == front_) { if (!top(b)) SetWindowPos(b, HWND_TOPMOST, 0, 0, 0, 0, f); return; }
  HWND under = GetWindow(b, GW_HWNDNEXT); while (under && under != o.h && !IsWindowVisible(under)) under = GetWindow(under, GW_HWNDNEXT); if (under == o.h && top(b) == top(o.h)) return;  // e deja la locul ei, chiar deasupra ferestrei
  if (top(b) && !top(o.h)) SetWindowPos(b, HWND_NOTOPMOST, 0, 0, 0, 0, f); HWND over = GetWindow(o.h, GW_HWNDPREV); if (over == b) return; SetWindowPos(b, over && top(over) == top(o.h) ? over : top(o.h) ? HWND_TOPMOST : HWND_TOP, 0, 0, 0, 0, f);
}
void Frames::place(One& o) {
  if (!o_.dots) return; HWND h = o.h; const bool lead = h == front_; RectI at{}; std::vector<Spot> v; float s = 1, mid = 0; bool wait = false, bare = false; if (h && IsWindow(h)) {
    LONG st = GetWindowLongW(h, GWL_STYLE), ex = GetWindowLongW(h, GWL_EXSTYLE); int cloak = 0; DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloak, sizeof cloak); DWORD pid = 0; GetWindowThreadProcessId(h, &pid); RECT w{}, b{}; GetWindowRect(h, &w); FrameFacts f{IsWindowVisible(h) && !cloak, (st & WS_CAPTION) == WS_CAPTION, (st & WS_SYSMENU) != 0, (ex & WS_EX_TOOLWINDOW) != 0, pid == GetCurrentProcessId() && !pretend_, IsIconic(h) != FALSE, full_}; if (!f.menu) { wchar_t c[60] = L""; GetClassNameW(h, c, 60); f.own = draws_own_buttons(c); }
    if (wants_dots(f) && !(dragging_ && lead)) {
      s = float(GetDpiForWindow(h)) / 96; auto fr = frame_of(h); int right = fr.x + fr.w;
      if (FAILED(DwmGetWindowAttribute(h, DWMWA_CAPTION_BUTTON_BOUNDS, &b, sizeof b))) b = {}; int n = dots_in(b.right - b.left, s), low = int(w.top) + int(b.bottom) - fr.y; ask(o, fr, n, low); int classic = GetSystemMetricsForDpi(SM_CXSIZE, GetDpiForWindow(h)); bool old = o.got.sure && old_frame(o.got, n, classic); auto drawn = [&](int end) { v = drawn_spots(n, s); int x0 = std::min(v.front().x, int(w.left) + int(b.left) - right); for (auto& q : v) q.x -= x0; at = {right + x0, fr.y, -x0, end + int(s + .5f)}; mid = float(end) / 2; };  // un rând în plus: Windows raportează cu unul mai puțin
      if (o.got.sure && !old) { int x0 = o.got.spots.front().x, x1 = o.got.spots.back().x + o.got.spots.back().w; at = {right + x0, fr.y + o.got.top, x1 - x0, o.got.bottom - o.got.top}; v = o.got.spots; for (auto& q : v) q.x -= x0; mid = float(o.got.bottom) / 2 - float(o.got.top); bare = true; }
      else if (old || (o.plain && n)) { drawn(low); bare = true; }  // rama obișnuită: răspunde după măsurile din Windows-ul vechi, dar butoanele sunt desenate după cele noi
      else if (o.reach && (o.job || GetTickCount64() - o.seen < 900) && GetTickCount64() - o.seen < 2500) wait = true;  // fereastra abia s-a deschis și încă nu știe să răspundă
      else if (n) { wchar_t c[40] = L""; GetClassNameW(h, c, 40); int own = !wcscmp(c, L"CASCADIA_HOSTING_WINDOW_CLASS") ? int(41 * s) : !wcsncmp(c, L"Chrome_WidgetWin", 16) ? int(40 * s) : 0; drawn(std::clamp(std::max({low, o.got.bottom, own}), int(22 * s), int(64 * s))); } } }  // programul nu spune unde îi sunt butoanele, sau e pornit ca administrator: acoperim toată bucata lui de bară
  if (v.empty() || at.w < 10) { o.w.show(false); o.at = {}; if (!wait) o.spots.clear(); o.hot = o.down = -1; o.in = false; return; } o.spots = v; o.s = s; bool big = IsZoomed(h) != FALSE; auto key = t_.id + std::to_string(at.w) + "x" + std::to_string(at.h) + (big ? "m" : "") + (bare ? "b" : "") + std::to_string(int(mid)) + char('b' + o.hot) + char('b' + o.down); for (auto& q : v) key += std::format("/{},{},{}", q.x, q.w, q.kind); if (!o.w.hwnd()) { o.w.create(L"Butoane", WS_EX_NOACTIVATE, at, [this, &o](HWND q, UINT m, WPARAM a, LPARAM b2) { return msg(o, q, m, a, b2); }); o.drawn.clear(); }
  if (LONG_PTR ex = GetWindowLongPtrW(o.w.hwnd(), GWL_EXSTYLE), to = o.reach ? ex & ~LONG_PTR(WS_EX_TRANSPARENT) : ex | WS_EX_TRANSPARENT; ex != to) SetWindowLongPtrW(o.w.hwnd(), GWL_EXSTYLE, to);
  if (key != o.drawn) {
    o.drawn = key; Canvas c(at.w, at.h, s, t_.font); uint32_t p = plate(t_) << 8 | 255; float W = c.w(), H = c.h(), r = big ? 0.f : 7.f; c.fill({0, 0, W, H}, 0, 0x00000001); if (!bare) c.shape(std::format("M0 0H{}Q{} 0 {} {}V{}H12Q0 {} 0 {}Z", W - r, W, W, r, H, H, H - 12), p);  // bulinele stau direct pe bara programului; fundalul e aproape invizibil, dar ține mouse-ul la noi
    static const uint32_t col[] = {0xFEBC2EFF, 0x28C840FF, 0xFF5F57FF}, press[] = {0xD99A12FF, 0x1C9E31FF, 0xD93A33FF};
    for (int i = 0; i < int(v.size()); ++i) { Pt m{(float(v[size_t(i)].x) + float(v[size_t(i)].w) / 2) / s, mid / s}; int k = v[size_t(i)].kind; bool on = i == o.hot; c.circle(m, on ? 9.f : 8.2f, i == o.down ? press[k] : col[k]); uint32_t z = on ? 0x000000C4 : 0x00000078; float g = on ? 2.9f : 2.5f; if (k == 2) { c.line({m.x - g, m.y - g}, {m.x + g, m.y + g}, z, 1.4f); c.line({m.x + g, m.y - g}, {m.x - g, m.y + g}, z, 1.4f); } else { g += .5f; c.line({m.x - g, m.y}, {m.x + g, m.y}, z, 1.4f); if (k == 1) c.line({m.x, m.y - g}, {m.x, m.y + g}, z, 1.4f); } }
    o.w.present(c, {at.x, at.y}); o.at = at; }
  else if (!(at == o.at)) { SetWindowPos(o.w.hwnd(), nullptr, at.x, at.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); o.at = at; } if (!IsWindowVisible(o.w.hwnd())) o.w.show(true); level(o);
}
static HCURSOR make_cursor(const Theme& t, bool hand) {
  int px = std::clamp(GetSystemMetricsForDpi(SM_CXCURSOR, GetDpiForSystem()), 32, 256); float s = float(px) / 32; Canvas c(px, px, s, L"Segoe UI"); uint32_t in = t.neon ? 0x041018FF : 0x0B0D12FF, out = t.neon ? t.accent : 0xFFFFFFFF; const char* d = hand ? "M11.5 27C8 24 6.300 20.500 4.200 18.300C2.900 16.900 4.600 15 6.300 16L9.200 18V6.200C9.200 3.900 12.400 3.900 12.400 6.200V12.800C12.600 11 15.300 11.200 15.400 13C15.900 11.600 18.300 11.900 18.400 13.700C19 12.600 21.200 13 21.200 14.800V20.500C21.200 23.500 20.300 25.200 19 27Z" : "M3.500 2.200V21.500L8.100 17.300L11.200 24.300L14.600 22.800L11.500 16H17.700Z";
  c.push({.6f, 1.2f}); c.shape(d, 0x00000040, 0x00000040, 2.6f); c.pop(); c.shape(d, in, out, 1.700f); c.shape(d, in); auto v = c.pixels(); BITMAPV5HEADER h{}; h.bV5Size = sizeof h; h.bV5Width = px; h.bV5Height = -px; h.bV5Planes = 1; h.bV5BitCount = 32; h.bV5Compression = BI_BITFIELDS; h.bV5RedMask = 0xFF0000; h.bV5GreenMask = 0xFF00; h.bV5BlueMask = 0xFF; h.bV5AlphaMask = 0xFF000000; void* bits = nullptr; HDC dc = GetDC(nullptr); HBITMAP b = CreateDIBSection(dc, reinterpret_cast<BITMAPINFO*>(&h), DIB_RGB_COLORS, &bits, nullptr, 0), m = CreateBitmap(px, px, 1, 1, nullptr); ReleaseDC(nullptr, dc); if (!b || !m) return nullptr; memcpy(bits, v.data(), v.size() * 4); ICONINFO i{FALSE, DWORD((hand ? 10.8f : 3.5f) * s), DWORD((hand ? 4.f : 2.2f) * s), m, b}; auto cur = HCURSOR(CreateIconIndirect(&i)); DeleteObject(b); DeleteObject(m); return cur;
}
void own_cursor(bool on, const Theme& t) { static std::string now; auto want = on ? t.id : std::string(); if (want == now) return; now = want; SystemParametersInfoW(SPI_SETCURSORS, 0, nullptr, 0); if (!on) return; if (auto a = make_cursor(t, false)) SetSystemCursor(a, 32512); if (auto h = make_cursor(t, true)) SetSystemCursor(h, 32649); }  // nu se scrie nimic în setările Windows: la oprire revine cel ales de om
