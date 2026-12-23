// SPDX-License-Identifier: GPL-3.0-only
#include "core/taskbar.h"
#include <dwmapi.h>
#pragma comment(lib, "dwmapi")
static constexpr wchar_t kMark[] = L"DL.ascunsa"; static constexpr const wchar_t* kSide[] = {L"DL.x", L"DL.y", L"DL.w", L"DL.h"}; static constexpr int kShift = 1'000'000;  // 0 ar însemna „lipsește”
static void put(HWND h, const wchar_t* k, int v) { SetPropW(h, k, HANDLE(INT_PTR(v + kShift))); }
static int take(HWND h, const wchar_t* k) { return int(INT_PTR(RemovePropW(h, k))) - kShift; }
Taskbar::Taskbar(int o, std::wstring c, Desk d) : owner_(o), cls_(std::move(c)), desk_(std::move(d)) {}
Taskbar::Desk Taskbar::real_desk() {  // fără SPIF_UPDATEINIFILE: după o repornire totul e ca înainte
  return {[] { RECT r{}; SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0); return RectI{r.left, r.top, r.right - r.left, r.bottom - r.top}; }, [](RectI a, bool tell) { RECT r{a.x, a.y, a.x + a.w, a.y + a.h}; SystemParametersInfoW(SPI_SETWORKAREA, 0, &r, tell ? SPIF_SENDCHANGE : 0); }};
}
bool Taskbar::hidden_by_us() const { HWND h = hwnd(); return h && INT_PTR(GetPropW(h, kMark)) == owner_; }
bool Taskbar::hide(RectI work) {
  HWND h = hwnd(); if (!h) return false; auto mark = INT_PTR(GetPropW(h, kMark)); if (mark && mark != owner_) return false; auto now = desk_.get();
  if (!mark) { int v[] = {now.x, now.y, now.w, now.h}; for (int i = 0; i < 4; ++i) put(h, kSide[i], v[i]); if (!SetPropW(h, kMark, HANDLE(INT_PTR(owner_)))) return false; }
  if (IsWindowVisible(h)) ShowWindowAsync(h, SW_HIDE); if (!(now == work)) desk_.set(work, false); return true;  // fără anunț: altfel Windows pune la loc spațiul barei lui
}
void Taskbar::peek(bool on) { if (hidden_by_us()) ShowWindowAsync(hwnd(), on ? SW_SHOWNOACTIVATE : SW_HIDE); }
void Taskbar::restore() {
  if (!hidden_by_us()) return; HWND h = hwnd(); RectI r; int* v[] = {&r.x, &r.y, &r.w, &r.h}; for (int i = 0; i < 4; ++i) *v[i] = take(h, kSide[i]); RemovePropW(h, kMark); ShowWindowAsync(h, SW_SHOWNOACTIVATE); if (r.w > 0 && r.h > 0) desk_.set(r, true);
}
HWND WindowsIcons::desktop_icons() { HWND v = nullptr; EnumWindows([](HWND h, LPARAM p) -> BOOL { if (HWND d = FindWindowExW(h, nullptr, L"SHELLDLL_DefView", nullptr)) { *reinterpret_cast<HWND*>(p) = FindWindowExW(d, nullptr, L"SysListView32", nullptr); return FALSE; } return TRUE; }, LPARAM(&v)); return v; }
bool WindowsIcons::hidden_by_us() const { HWND h = find_(); return h && INT_PTR(GetPropW(h, mark_)) == owner_; }
bool WindowsIcons::hide() { HWND h = find_(); if (!h) return false; auto mark = INT_PTR(GetPropW(h, mark_)); if (mark && mark != owner_) return false; bool seen = (GetWindowLongW(h, GWL_STYLE) & WS_VISIBLE) != 0; if (!mark) { if (!seen || !SetPropW(h, mark_, HANDLE(INT_PTR(owner_)))) return false; } if (seen) ShowWindowAsync(h, SW_HIDE); return true; }
bool WindowsIcons::came_back() const { HWND h = find_(); return h && INT_PTR(GetPropW(h, mark_)) == owner_ && (GetWindowLongW(h, GWL_STYLE) & WS_VISIBLE); }
HWND dexmate_window() { HWND v = nullptr; EnumWindows([](HWND h, LPARAM p) -> BOOL { wchar_t t[32], c[32], f[MAX_PATH]; if (!GetWindowTextW(h, t, 32) || wcscmp(t, L"DexMate") || !GetClassNameW(h, c, 32) || wcscmp(c, L"TkTopLevel")) return TRUE; DWORD pid = 0, n = MAX_PATH; GetWindowThreadProcessId(h, &pid); HANDLE q = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); bool ok = q && QueryFullProcessImageNameW(q, 0, f, &n) && std::wstring(f, n).ends_with(L"\\DexMate.exe"); if (q) CloseHandle(q); if (!ok) return TRUE; *reinterpret_cast<HWND*>(p) = h; return FALSE; }, LPARAM(&v)); return v; }
void WindowsIcons::restore() { HWND h = find_(); if (!h || INT_PTR(GetPropW(h, mark_)) != owner_) return; RemovePropW(h, mark_); ShowWindowAsync(h, SW_SHOWNOACTIVATE); }
void plain_windows() { SystemParametersInfoW(SPI_SETCURSORS, 0, nullptr, 0); EnumWindows([](HWND h, LPARAM) -> BOOL { if (IsWindowVisible(h) && (GetWindowLongW(h, GWL_STYLE) & WS_SYSMENU)) for (DWORD k : {34, 35, 36}) { COLORREF none = 0xFFFFFFFF; DwmSetWindowAttribute(h, k, &none, sizeof none); } return TRUE; }, 0); }
