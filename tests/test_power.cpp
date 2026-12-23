// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/power_panel.h"
#include "app/theme_view.h"
#include "app/top_bar.h"
#include "core/strings_ro.h"
#include "core/season.h"
// Nicio probă nu cheamă do_power: aici se numără numai ce s-ar fi cerut.
TEST(power_button_always_in_the_corner) {  // ultimul din dreapta, în orice temă și la orice lățime
  Snapshot n; Live l; l.snap = &n; l.now = 1'800'000'000'000; l.sys = {82, 18, 46, 40, false, false, true, true, 181, 512, L"Acasă"}; for (int k = 0; k < kThemes; ++k) for (float W : {1920.f, 1536.f, 1280.f, 900.f}) { Settings s; auto t = find_theme(theme_card(k).id); auto v = top_items(l, s, t, L"Un program", W, kNotchRoom); CHECK(!v.empty() && v.back().kind == TopItem::Power); CHECK(v.back().r.x + v.back().r.w <= W && v.back().r.w >= 30); int c = 0; for (auto& i : v) c += i.kind == TopItem::Power; CHECK(c == 1); }
  Settings s; s.top.power = false; for (auto& i : top_items(l, s, find_theme(""), L"", 1536, kNotchRoom)) CHECK(i.kind != TopItem::Power); s = {}; s.top.clock = s.top.status = s.top.menus = false; CHECK(top_items(l, s, find_theme(""), L"", 1536, kNotchRoom).back().kind == TopItem::Power); }
TEST(power_menu_says_what_it_does) {
  std::vector<Power> got; auto r = power_rows([&](Power p) { got.push_back(p); }); std::vector<std::wstring> names; for (auto& x : r) if (x.run) { names.push_back(x.text); x.run(); } CHECK(names == std::vector<std::wstring>({ro::kSleep, ro::kRestart, ro::kShutdown, ro::kLockPc, ro::kSignOut})); CHECK(got == std::vector<Power>({Power::Sleep, Power::Restart, Power::Shutdown, Power::Lock, Power::SignOut}));
  CHECK(!r[0].run && r[0].text == ro::kPowerQuiet); CHECK(menu_size(r, find_theme("")).cx < 380); CHECK(!power_asks(Power::Sleep) && !power_asks(Power::Lock) && power_asks(Power::Restart) && power_asks(Power::Shutdown) && power_asks(Power::SignOut)); }
TEST(power_question_before_closing_everything) {
  wchar_t d[300]; bool save = GetEnvironmentVariableW(L"DL_SHOTS", d, 300) > 0; for (int k = 0; k < kThemes; ++k) for (auto p : {Power::Shutdown, Power::Restart, Power::SignOut}) { auto t = find_theme(theme_card(k).id); int yes = 0, no = 0; Canvas c(int(kPowerAskW * 2), int(kPowerAskH * 2), 2, t.font); c.fill({0, 0, kPowerAskW, kPowerAskH}, 22, t.bright ? 0xF7E8F2FF : 0x14202FFF); Ui u(c, t); build_power_ask(u, p, [&] { ++yes; }, [&] { ++no; }); CHECK(u.hots.size() == 2); for (auto& h : u.hots) CHECK(h.r.x >= 0 && h.r.x + h.r.w <= kPowerAskW && h.r.y + h.r.h <= kPowerAskH);
    CHECK(u.press(p == Power::Restart ? ro::kSureRestart : p == Power::SignOut ? ro::kSureSignOut : ro::kSureShutdown)); CHECK(yes == 1 && no == 0); CHECK(u.press(ro::kNo)); CHECK(yes == 1 && no == 1); if (save && k == 0) { auto px = c.pixels(); save_png(std::filesystem::path(d) / (L"oprire-" + std::to_wstring(int(p)) + L".png"), px, c.pw(), c.ph()); } }
  Canvas m(8, 8, 1, find_theme("").font); float h = 0; m.measure(ro::kPowerNoAlarm, {13.5f, 0, 600}, kPowerAskW - 116, &h); CHECK(h <= 58); m.measure(ro::kPowerSave, {13.5f, 0, 500}, 10000); CHECK(m.measure(ro::kPowerSave, {13.5f, 0, 500}) < kPowerAskW - 116); }
TEST(power_setting_kept) { TmpDir q; Settings s; s.widgets = default_layout(Therapy::Pens); CHECK(s.top.power); s.top.power = false; CHECK(save_settings(q.p, s)); CHECK(!load_settings(q.p).top.power); }
