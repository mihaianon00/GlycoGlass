// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "app/effects.h"
#include "app/desktop_watch.h"
#include <windows.h>
#include <algorithm>
static FxPlan plan(bool snow, bool lights, bool santa) { FxPlan p; p.show = {snow, lights, santa}; p.mon = {-4000, -4000, 600, 400}; p.s = 1; p.ground = -4000 + 380; return p; }  // în afara ecranului
static int windows() { int n = 0; EnumWindows([](HWND h, LPARAM l) { DWORD p; GetWindowThreadProcessId(h, &p); wchar_t c[32] = L""; GetClassNameW(h, c, 32); if (p == GetCurrentProcessId() && (!wcscmp(c, L"DL-efecte") || IsWindowVisible(h))) ++*reinterpret_cast<int*>(l); return TRUE; }, LPARAM(&n)); return n; }
TEST(effects_start_and_leave_nothing) {
  int was = windows(); Effects e; CHECK(!e.running()); e.set(plan(true, true, true)); CHECK(e.running()); CHECK(windows() > was); CHECK(IsWindowVisible(e.hwnd())); auto x = GetWindowLongW(e.hwnd(), GWL_EXSTYLE); CHECK((x & WS_EX_TRANSPARENT) && (x & WS_EX_NOACTIVATE) && !(x & WS_EX_TOPMOST)); e.stop(); CHECK(!e.running()); CHECK(windows() == was); }
TEST(effects_nothing_asked_nothing_runs) { Effects e; e.set(plan(true, false, false)); CHECK(e.running()); e.set(plan(false, false, false)); CHECK(!e.running()); CHECK(e.hwnd() == nullptr); }
TEST(effects_same_plan_keeps_window) { Effects e; e.set(plan(true, true, false)); auto h = e.hwnd(); e.set(plan(true, true, false)); CHECK(e.hwnd() == h); auto p = plan(true, true, false); p.amount = 2; e.set(p); CHECK(e.running()); }
TEST(effects_hide_and_show) { Effects e; e.set(plan(true, false, false)); e.hide(true); CHECK(!IsWindowVisible(e.hwnd())); CHECK(e.running()); e.hide(false); CHECK(IsWindowVisible(e.hwnd())); Effects late; late.hide(true); late.set(plan(true, false, false)); CHECK(late.running()); CHECK(!IsWindowVisible(late.hwnd())); }
TEST(effects_count_grows) { CHECK(flurry_count(0, 1536, 960) < flurry_count(1, 1536, 960)); CHECK(flurry_count(1, 1536, 960) < flurry_count(2, 1536, 960)); CHECK(flurry_count(9, 9000, 9000) <= 80); CHECK(flurry_count(-3, 1, 1) > 0); }
TEST(effects_snow_falls_and_returns) { float was = fall_at(300, 60, 0, 1000, 80); CHECK(was == 300); bool wrapped = false; for (float t = .1f; t < 40; t += .1f) { float y = fall_at(300, 60, t, 1000, 80); CHECK(y >= -80.01f && y <= 1000.01f); if (y < was) { wrapped = true; CHECK(was > 990 && y < -70); } was = y; } CHECK(wrapped); }
TEST(effects_santa_waves_then_rests) { float top = 0; for (float t = 0; t < 2.4f; t += .01f) top = std::max(top, wave_at(t)); CHECK(top > 11 && top < 14); for (float t = 2.5f; t < 12.9f; t += .1f) CHECK(wave_at(t) == 0); CHECK(wave_at(13.2f) != 0); }
TEST(effects_slower_on_battery_is_new_plan) { auto a = plan(true, true, true), b = a; b.fps = 20; CHECK(!(a == b)); }
TEST(effects_moves) {  // aceeași fereastră, la două momente: fulgii s-au mișcat fără ca noi să lucrăm
  Effects e; auto p = plan(true, false, false); p.mon = {-600, 0, 590, 400}; e.set(p); auto shot = [&] { MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m); HDC s = GetDC(nullptr), d = CreateCompatibleDC(s); BITMAPINFO b{}; b.bmiHeader = {sizeof(BITMAPINFOHEADER), 590, -400, 1, 32, BI_RGB}; void* q; HBITMAP h = CreateDIBSection(s, &b, 0, &q, nullptr, 0); auto o = SelectObject(d, h); PrintWindow(e.hwnd(), d, 2); GdiFlush(); std::vector<uint32_t> v(static_cast<uint32_t*>(q), static_cast<uint32_t*>(q) + 590 * 400); SelectObject(d, o); DeleteObject(h); DeleteDC(d); ReleaseDC(nullptr, s); return v; };
  auto lit = [](auto& v) { int n = 0; for (auto x : v) n += (x & 0xFFFFFF) > 0x404040; return n; }; Sleep(250); auto a = shot(); for (int i = 0; i < 40 && lit(a) <= 100; ++i) { Sleep(200); a = shot(); } auto b = a; for (int i = 0; i < 40 && a == b; ++i) { Sleep(250); b = shot(); }  /* pe un laptop încet, desenul vine mai târziu */ CHECK(lit(a) > 100); CHECK(a != b); }
TEST(effects_rest_under_maximized_window) { RectI a{0, 0, 3072, 1824}; CHECK(hides_all({-16, -16, 3104, 1856}, a)); CHECK(hides_all({0, 0, 3072, 1824}, a)); CHECK(!hides_all({0, 0, 1536, 1824}, a)); CHECK(!hides_all({200, 100, 2600, 1500}, a)); }
