// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "core/runtime.h"
#include <dwmapi.h>
#include "app/bar_window.h"
TEST(barrules_when_visible) {
  auto v = [](BarHide h, auto f) { BarRules r; r.hide = h; f(r); return r.visible(); }; auto no = [](BarRules&) {}; auto cov = [](BarRules& r) { r.covered = true; };
  CHECK(v(BarHide::Never, no)); CHECK(v(BarHide::Never, cov)); CHECK(v(BarHide::Smart, no)); CHECK(!v(BarHide::Smart, cov)); CHECK(!v(BarHide::Always, no)); CHECK(v(BarHide::Always, [](BarRules& r) { r.near_edge = true; })); CHECK(v(BarHide::Smart, [](BarRules& r) { r.covered = r.near_edge = true; })); CHECK(v(BarHide::Smart, [](BarRules& r) { r.covered = r.held = true; })); CHECK(v(BarHide::Smart, [](BarRules& r) { r.covered = r.intro = true; }));
  for (auto h : {BarHide::Never, BarHide::Smart, BarHide::Always}) CHECK(!v(h, [](BarRules& r) { r.full_screen = r.near_edge = r.held = r.intro = true; })); CHECK(!v(BarHide::Never, [](BarRules& r) { r.on = false; }));
}
// Bara adevărată, ascunsă ochiului (cloak), cu mouse-ul trimis ca mesaj: nu mișcăm mouse-ul omului. Windows ar anunța imediat că mouse-ul „a plecat”; pe acela îl oprim noi până cerem plecarea.
struct BarRig {
  std::vector<Cell> clicks; std::vector<BarItem> items; Snapshot snap; Live live; Settings set; std::unique_ptr<BarWindow> b;
  explicit BarRig(int pins, bool spill = true) {
    BarEvents e; e.click = [this](Cell c, bool) { clicks.push_back(c); }; e.item = [this](BarItem i, int) { items.push_back(i); }; b = std::make_unique<BarWindow>(std::move(e)); int64_t now = utc_now_ms(); for (int i = 20; i >= 0; --i) snap.last24h.push_back({now - i * 300'000ll, 120, Trend::Flat}); snap.extras.iob_u = 2.1; snap.extras.sensor_ms = now - 86'400'000; live.snap = &snap; live.now = now; live.sys.battery = 70; set.bar.hide = BarHide::Never; set.bar.spill = spill; set.bar.magnify = false;
    b->update(live); b->set(set, true); hide(); std::vector<BarApp> a; a.resize(size_t(pins)); for (size_t i = 0; i < a.size(); ++i) { a[i].pinned = true; a[i].name = L"P"; a[i].target = L"p" + std::to_wstring(i); } b->apps(a, nullptr); b->update(live); pump(600); }
  static void hide() { EnumThreadWindows(GetCurrentThreadId(), [](HWND h, LPARAM) -> BOOL { BOOL on = TRUE; DwmSetWindowAttribute(h, DWMWA_CLOAK, &on, sizeof on); return TRUE; }, 0); }
  void pump(int ms) { auto end = GetTickCount64() + ULONGLONG(ms); while (GetTickCount64() < end) { MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) if (m.message != WM_MOUSELEAVE) DispatchMessageW(&m); hide(); Sleep(5); } }
  static LPARAM at(HWND h, POINT p) { ScreenToClient(h, &p); return MAKELPARAM(p.x, p.y); }
  void move(POINT p) { SendMessageW(b->hwnd(), WM_MOUSEMOVE, 0, at(b->hwnd(), p)); } void leave() { SendMessageW(b->hwnd(), WM_MOUSELEAVE, 0, 0); } void press(POINT p) { SendMessageW(b->hwnd(), WM_LBUTTONDOWN, 1, at(b->hwnd(), p)); SendMessageW(b->hwnd(), WM_LBUTTONUP, 0, at(b->hwnd(), p)); }
  static HWND drawer() { HWND r = nullptr; EnumThreadWindows(GetCurrentThreadId(), [](HWND h, LPARAM l) -> BOOL { wchar_t t[20]; GetWindowTextW(h, t, 20); if (!wcscmp(t, L"Sertar")) { *reinterpret_cast<HWND*>(l) = h; return FALSE; } return TRUE; }, LPARAM(&r)); return r; }
  POINT figure() const { auto r = b->rect(); LONG y = r.y + r.h / 4; RectI first{}; for (LONG x = r.x; x < r.x + r.w; x += 4) if (auto q = b->item_under({x, y}); q.w > 0) { if (!first.w) first = q; else if (q.x != first.x) return {q.x + q.w / 2, y}; } return {}; }
};
TEST(barwindow_figures_rise_under_the_mouse) {
  BarRig r(4); POINT p = r.figure(); CHECK(p.x > 0); CHECK(r.b->drawer() == Drawer::None); r.move(p); r.pump(120); CHECK(r.b->drawer() == Drawer::None); r.pump(300); CHECK(r.b->drawer() == Drawer::Figures); HWND d = BarRig::drawer(); CHECK(d); if (!d) return; RECT q; GetWindowRect(d, &q); CHECK(q.bottom <= r.b->rect().y);
  r.leave(); SendMessageW(d, WM_MOUSEMOVE, 0, MAKELPARAM(60, 60)); r.pump(700); CHECK(r.b->drawer() == Drawer::Figures);  // mouse-ul a urcat pe sertar
  SendMessageW(d, WM_LBUTTONDOWN, 1, MAKELPARAM(60, 60)); SendMessageW(d, WM_LBUTTONUP, 0, MAKELPARAM(60, 60)); CHECK(r.items.size() == 1 && r.items[0] == BarItem::InRange); CHECK(r.b->drawer() == Drawer::None);
  r.move(p); r.pump(400); CHECK(r.b->drawer() == Drawer::Figures); r.leave(); r.pump(600); CHECK(r.b->drawer() == Drawer::None); CHECK(!BarRig::drawer()); }
TEST(barwindow_the_rest_of_the_programs) {
  BarRig r(40); auto c = r.b->cell_rect(CellKind::More); CHECK(c.w > 0); POINT p{c.x + c.w / 2, c.y + c.h / 2}; r.move(p); r.pump(400); CHECK(r.b->drawer() == Drawer::Apps); r.leave(); r.pump(600); CHECK(r.b->drawer() == Drawer::None);
  r.press(p); CHECK(r.b->drawer() == Drawer::Apps); r.leave(); r.pump(700); CHECK(r.b->drawer() == Drawer::Apps); r.press(p); CHECK(r.b->drawer() == Drawer::None);  // a doua apăsare îl închide
  r.press(p); HWND d = BarRig::drawer(); CHECK(d); if (!d) return; SendMessageW(d, WM_LBUTTONDOWN, 1, MAKELPARAM(60, 60)); SendMessageW(d, WM_LBUTTONUP, 0, MAKELPARAM(60, 60)); CHECK(r.clicks.size() == 1 && r.clicks[0].kind == CellKind::App && r.clicks[0].app >= 10); CHECK(r.b->drawer() == Drawer::None); }
TEST(barwindow_drawer_can_be_turned_off) { BarRig r(40, false); CHECK(r.b->cell_rect(CellKind::More).w == 0); r.move(r.figure()); r.pump(400); CHECK(r.b->drawer() == Drawer::None); }
TEST(barwindow_never_stays_stuck) {  // văzut pe viu: barele nu se mai închideau. Aici Windows „uită” să anunțe plecarea mouse-ului
  BarRig r(40); POINT away{60, 300}; r.b->mouse_is(away); r.set.bar.hide = BarHide::Always; r.b->set(r.set, true); BarRig::hide(); r.pump(700); CHECK(!r.b->visible()); r.b->other(true); r.pump(300); CHECK(r.b->visible()); r.pump(4200); CHECK(!r.b->visible());  // bara de sus nu a mai anunțat plecarea
  auto q = r.b->rect(); r.b->mouse_is(POINT{q.x + q.w / 2, q.y + q.h / 2}); r.b->other(true); r.pump(5000); CHECK(r.b->visible());  // cât mouse-ul chiar e pe bară, bara stă
  auto c = r.b->cell_rect(CellKind::More); POINT p{c.x + c.w / 2, c.y + c.h / 2}; r.move(p); r.press(p); CHECK(r.b->drawer() == Drawer::Apps); r.b->mouse_is(away); r.pump(4200); CHECK(r.b->drawer() == Drawer::None); r.pump(800); CHECK(!r.b->visible()); }  // sertar apăsat și mouse plecat fără veste
