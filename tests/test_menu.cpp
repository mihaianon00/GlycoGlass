// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "app/menu.h"
static std::vector<MenuRow> rows(int& hit) { return {{L"Titlu", nullptr}, {L"Unu", [&] { hit = 1; }, 0xE8A7}, {L"", nullptr, 0, false, true}, {L"Doi, cu un text destul de lung", [&] { hit = 2; }, 0, true}, {L"Închide", [&] { hit = 3; }, 0, false, false, true}}; }
TEST(menu_rows_press) { int hit = 0; auto v = rows(hit); auto t = find_theme(""); auto z = menu_size(v, t); CHECK(z.cx > 150 && z.cx <= 380); CHECK(z.cy == 16 + 4 * 36 + 11); Canvas c(z.cx, z.cy, 1, t.font); Ui u(c, t); size_t got = 99; build_menu(u, v, [&](size_t i) { got = i; v[i].run(); }); CHECK(u.hots.size() == 3); CHECK(u.press(L"Doi, cu un text destul de lung")); CHECK(got == 3 && hit == 2); CHECK(!u.press(L"Titlu")); }
TEST(menu_window_click_closes_then_runs) {  // în afara ecranului și fără focus, ca să nu deranjeze
  int hit = 0; Panel p; auto v = rows(hit); bool open_when_run = true; v[1].run = [&] { hit = 1; open_when_run = p.is_open(); }; auto t = find_theme(""); auto z = menu_size(v, t); Panel::Opt o; o.focus = o.movable = false;
  p.open(L"", {-20000, 300, z.cx, z.cy}, 1, t, {}, [&](Ui& u) { build_menu(u, v, [&](size_t i) { auto f = v[i].run; p.close(); f(); }); }, nullptr, o); CHECK(p.is_open()); HWND h = p.hwnd(); LPARAM at = MAKELPARAM(60, 8 + 36 + 18); SendMessageW(h, WM_MOUSEMOVE, 0, at); SendMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, at); SendMessageW(h, WM_LBUTTONUP, 0, at); CHECK(hit == 1); CHECK(!open_when_run); CHECK(!p.is_open());
}
TEST(menu_long_row_fits) { Theme t = find_theme(""); std::vector<MenuRow> v{{std::wstring(300, L'x'), [] {}}}; CHECK(menu_size(v, t).cx == 380); }
TEST(menu_press_elsewhere_closes) {  // „în altă parte” înseamnă nici pe fereastră, nici pe butonul care a deschis-o
  RectI panel{100, 100, 200, 300}, button{50, 500, 80, 60}; CHECK(!press_outside({150, 200}, panel, button)); CHECK(!press_outside({60, 520}, panel, button)); CHECK(press_outside({10, 10}, panel, button)); CHECK(press_outside({300, 400}, panel, button)); CHECK(press_outside({60, 520}, panel, {})); }
TEST(menu_light_panel_shuts_without_focus) { Panel p; bool shut = false; Panel::Opt o; o.focus = o.movable = false; o.light = true; p.open(L"", {-20000, 300, 200, 200}, 1, find_theme(""), {}, [](Ui&) {}, [&] { shut = true; p.close(); }, o); CHECK(p.is_open()); SendMessageW(p.hwnd(), WM_CLOSE, 0, 0); CHECK(shut); CHECK(!p.is_open()); }
