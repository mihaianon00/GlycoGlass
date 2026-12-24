// SPDX-License-Identifier: GPL-3.0-only
#include "app/desktop_watch.h"
#include "core/app_name.h"
#include <algorithm>
DesktopWatch* DesktopWatch::self_ = nullptr;
bool is_full_screen(LONG_PTR s, RectI f, RectI m) { return f.x <= m.x && f.y <= m.y && f.x + f.w >= m.x + m.w && f.y + f.h >= m.y + m.h && (s & WS_CAPTION) != WS_CAPTION && !(s & WS_THICKFRAME); }
DesktopWatch::DesktopWatch(std::function<void()> f, std::function<void()> t, std::function<void()> moved) : f_(std::move(f)), tray_(std::move(t)), moved_(std::move(moved)) {
  self_ = this; w_.create(L"", WS_EX_NOACTIVATE, {0, 0, 1, 1}, [this](HWND, UINT m, WPARAM w, LPARAM) { return msg(m, w); }); shell_ = RegisterWindowMessageW(L"SHELLHOOK"); made_ = RegisterWindowMessageW(L"TaskbarCreated"); RegisterShellHookWindow(w_.hwnd());
  for (auto [a, b] : {std::pair<DWORD, DWORD>{EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND}, {EVENT_SYSTEM_MOVESIZEEND, EVENT_SYSTEM_MOVESIZEEND}, {EVENT_SYSTEM_MINIMIZESTART, EVENT_SYSTEM_MINIMIZEEND}, {EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE}, {EVENT_OBJECT_CLOAKED, EVENT_OBJECT_UNCLOAKED}}) hooks_.push_back(SetWinEventHook(a, b, nullptr, event, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS)); hook_tray();
}
DesktopWatch::~DesktopWatch() { DeregisterShellHookWindow(w_.hwnd()); for (auto h : hooks_) UnhookWinEvent(h); if (tray_hook_) UnhookWinEvent(tray_hook_); w_.destroy(); self_ = nullptr; }
void DesktopWatch::hook_tray() { if (tray_hook_) UnhookWinEvent(tray_hook_); tray_hook_ = nullptr; DWORD p = 0; if (DWORD t = GetWindowThreadProcessId(FindWindowW(L"Shell_TrayWnd", nullptr), &p)) tray_hook_ = SetWinEventHook(EVENT_OBJECT_SHOW, EVENT_OBJECT_SHOW, nullptr, event, p, t, WINEVENT_OUTOFCONTEXT); }
void CALLBACK DesktopWatch::event(HWINEVENTHOOK k, DWORD e, HWND h, LONG obj, LONG, DWORD, DWORD) {
  if (!self_ || obj != OBJID_WINDOW || !h) return; if (k == self_->tray_hook_) { if (h == FindWindowW(L"Shell_TrayWnd", nullptr)) self_->tray_(); return; } if (e == EVENT_OBJECT_LOCATIONCHANGE) { if (h == self_->front_) SetTimer(self_->w_.hwnd(), 2, 60, nullptr); return; } SetTimer(self_->w_.hwnd(), 1, 90, nullptr);
}
std::optional<LRESULT> DesktopWatch::msg(UINT m, WPARAM w) {
  if (m == shell_ && shell_) { if (w == HSHELL_REDRAW || w == HSHELL_FLASH) return 0; SetTimer(w_.hwnd(), 1, 90, nullptr); return 0; } if (m == made_ && made_) { hook_tray(); tray_(); return 0; } if (m == WM_TIMER && w == 1) { KillTimer(w_.hwnd(), 1); KillTimer(w_.hwnd(), 2); refresh(); return 0; } if (m == WM_TIMER && w == 2) { KillTimer(w_.hwnd(), 2); moved(); return 0; } return {};
}
void DesktopWatch::refresh() { v_ = list_windows(); front_ = GetForegroundWindow(); at_.clear(); for (auto& x : v_) if (!x.minimized) at_.push_back({x.h, frame_of(x.h)}); look(); f_(); }
void DesktopWatch::moved() {  // s-a mutat numai fereastra din față: restul nu se mai citește
  if (!IsWindow(front_) || GetForegroundWindow() != front_) { refresh(); return; } bool small = IsIconic(front_) != FALSE; auto i = std::find_if(at_.begin(), at_.end(), [&](auto& x) { return x.first == front_; }); if (small != (i == at_.end()) && std::any_of(v_.begin(), v_.end(), [&](auto& x) { return x.h == front_; })) { refresh(); return; } if (i != at_.end()) i->second = frame_of(front_); look(); if (moved_) moved_();
}
void DesktopWatch::look() {
  full_ = false; wchar_t c[64] = L""; GetClassNameW(front_, c, 64); std::wstring k = c; if (!front_ || !IsWindowVisible(front_)) return; for (auto x : {L"Progman", L"WorkerW", L"Shell_TrayWnd", L"Windows.UI.Core.CoreWindow", L"XamlExplorerHostIslandWindow", kAppName}) if (k == x) return;
  DWORD p = 0; GetWindowThreadProcessId(front_, &p); auto r = frame_of(front_); if (p != GetCurrentProcessId()) full_ = is_full_screen(GetWindowLongPtrW(front_, GWL_STYLE), r, monitor_at({LONG(r.x + r.w / 2), LONG(r.y + r.h / 2)}));
}
bool DesktopWatch::covered(RectI b) const { return std::any_of(at_.begin(), at_.end(), [&](auto& x) { auto& r = x.second; return r.x < b.x + b.w && r.x + r.w > b.x && r.y < b.y + b.h && r.y + r.h > b.y; }); }
bool DesktopWatch::filled(RectI b) const { return std::any_of(at_.begin(), at_.end(), [&](auto& x) { return hides_all(x.second, b); }); }
bool hides_all(RectI r, RectI b) { int t = b.h / 50; return r.x <= b.x + t && r.y <= b.y + t && r.x + r.w >= b.x + b.w - t && r.y + r.h >= b.y + b.h - t; }
bool under_desktop(HWND w) {
  wchar_t c[32]; auto desk = [&](HWND h) { return GetClassNameW(h, c, 32) && (!wcscmp(c, L"WorkerW") || !wcscmp(c, L"Progman")); }; for (HWND h = GetWindow(w, GW_HWNDPREV); h; h = GetWindow(h, GW_HWNDPREV)) if (IsWindowVisible(h) && desk(h)) return true;
  return (GetWindowLongW(w, GWL_EXSTYLE) & WS_EX_TOPMOST) && desk(GetForegroundWindow());
}
static bool is_desktop(HWND h) { wchar_t c[32]; return h && IsWindowVisible(h) && GetClassNameW(h, c, 32) && (!wcscmp(c, L"Progman") || !wcscmp(c, L"WorkerW")); }
void stay_low(HWND h, bool& was_up) {
  constexpr UINT f = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE; bool up = was_up && is_desktop(GetForegroundWindow()); for (HWND q = GetWindow(h, GW_HWNDPREV); q && !up; q = GetWindow(q, GW_HWNDPREV)) up = is_desktop(q); was_up = up;
  if (!up) { SetWindowPos(h, HWND_NOTOPMOST, 0, 0, 0, 0, f); SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, f); return; }
  HWND last = nullptr; for (HWND q = GetTopWindow(nullptr); q && (GetWindowLongW(q, GWL_EXSTYLE) & WS_EX_TOPMOST); q = GetWindow(q, GW_HWNDNEXT)) last = q; if (last && last != h) SetWindowPos(h, last, 0, 0, 0, 0, f);  // desktopul adus în față: ultima dintre ferestrele „mereu sus”, deci sub bară și sub cifre
}
