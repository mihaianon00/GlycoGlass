// SPDX-License-Identifier: GPL-3.0-only
#include "app/desk_menu.h"
#include "app/desktop_watch.h"
#include "core/strings_ro.h"
#include "core/taskbar.h"
#include "ui/drop.h"
#include <windowsx.h>
static const MenuRow kGap{L"", nullptr, 0, false, true};
std::vector<MenuRow> widget_menu(const Widget& w, const MenuActions& a) {
  return {{ro::kEdit, a.edit, 0xE70F}, {ro::kPickTheme, a.theme, 0xE790}, {ro::kPickBack, a.picture, 0xEB9F}, kGap, {ro::kLinkWord, a.link, 0xE703}, {ro::kHelpMenu, a.unwell, 0xE95E}, kGap, {ro::kDiscreet, a.discreet, 0xE7B3, w.discreet}, {ro::kOnTop, a.on_top, 0xE840, w.on_top}, {ro::kLock, a.lock, 0xE72E, w.locked}, kGap, {ro::kToWindows, a.to_windows, 0xE7F4}, {ro::kExit, a.leave, 0xE7E8}}; }
std::vector<MenuRow> desk_menu(const MenuActions& a) {
  return {{ro::kPickBack, a.picture, 0xEB9F}, {ro::kPickTheme, a.theme, 0xE790}, {ro::kEdit, a.edit, 0xE70F}, kGap, {ro::kLinkWord, a.link, 0xE703}, {ro::kHelpMenu, a.unwell, 0xE95E}, kGap, {ro::kFilesApp, a.files, 0xE8B7}, {ro::kScreenSet, a.screen, 0xE7F8}, {ro::kWinMenu, a.windows_menu, 0xE712}, kGap, {ro::kGuideWord, a.guide, 0xE897}, {ro::kToWindows, a.to_windows, 0xE7F4}, {ro::kExit, a.leave, 0xE7E8}}; }
std::vector<MenuRow> tray_rows(const MenuActions& a) { return {{ro::kTrayOpen, a.open, 0xE8A7}, kGap, {ro::kLinkWord, a.link, 0xE703}, {ro::kHelpMenu, a.unwell, 0xE95E}, {ro::kTrayAlarms, a.alarms, 0xEA8F}, kGap, {ro::kLeaveStop, a.stop, 0xE7E8, false, false, true}}; }
bool DeskFloor::bare() { HWND h = WindowsIcons::desktop_icons(); return h && !(GetWindowLongW(h, GWL_STYLE) & WS_VISIBLE); }
void DeskFloor::set(bool on) {
  if (!on) { if (h_) { stop_drops(h_); DestroyWindow(h_); h_ = nullptr; } return; }
  RectI r{GetSystemMetrics(SM_XVIRTUALSCREEN), GetSystemMetrics(SM_YVIRTUALSCREEN), GetSystemMetrics(SM_CXVIRTUALSCREEN), GetSystemMetrics(SM_CYVIRTUALSCREEN)};
  if (!h_) {
    static ATOM a = [] { WNDCLASSW c{}; c.lpfnWndProc = proc; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"DL-podea"; c.hCursor = LoadCursorW(nullptr, IDC_ARROW); return RegisterClassW(&c); }(); (void)a;
    h_ = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"DL-podea", L"", WS_POPUP, r.x, r.y, r.w, r.h, nullptr, nullptr, GetModuleHandleW(nullptr), this); if (!h_) return; at_ = r; up_ = false;  // fără imagine: nu ocupă memorie pentru desen
    if (ev_.drop) accept_drops(h_, {[](POINT) { return true; }, nullptr, [this](POINT, std::vector<std::wstring> v) { ev_.drop(std::move(v)); }, true}); ShowWindow(h_, SW_SHOWNOACTIVATE); }
  else if (!(r == at_)) { SetWindowPos(h_, nullptr, r.x, r.y, r.w, r.h, SWP_NOZORDER | SWP_NOACTIVATE); at_ = r; } level(); }
void DeskFloor::level() { if (h_) stay_low(h_, up_); }
void DeskFloor::windows_menu(POINT p) { HWND l = WindowsIcons::desktop_icons(), v = l ? GetParent(l) : nullptr; if (!v) return; SetForegroundWindow(GetAncestor(v, GA_ROOT)); PostMessageW(v, WM_CONTEXTMENU, WPARAM(v), MAKELPARAM(p.x, p.y)); }
LRESULT CALLBACK DeskFloor::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams)); auto* f = reinterpret_cast<DeskFloor*>(GetWindowLongPtrW(h, GWLP_USERDATA));
  switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_ERASEBKGND: return 1; case WM_CLOSE: return 0;
    case WM_MOUSEMOVE: { HWND q = GetWindow(h, GW_HWNDNEXT); while (q && !IsWindowVisible(q)) q = GetWindow(q, GW_HWNDNEXT); DWORD p = 0; if (q) GetWindowThreadProcessId(q, &p); if (f && p == GetCurrentProcessId()) f->level(); return 0; }  // un widget a ajuns sub noi: coborâm la loc
    case WM_LBUTTONDOWN: SetForegroundWindow(FindWindowW(L"Progman", nullptr)); return 0;  // ca pe biroul Windows: fereastra din față își pierde rândul
    case WM_RBUTTONUP: { POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &p); if (f && f->ev_.menu) f->ev_.menu(p); return 0; } }
  return DefWindowProcW(h, m, w, l);
}
