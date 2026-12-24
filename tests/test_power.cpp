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
#include "app/tray_icon.h"
TEST(leave_keeps_the_alarms) {  // „Ieșire” întreabă ce se întâmplă cu alarmele; prima alegere le lasă pornite
  wchar_t d[300]; const bool save = GetEnvironmentVariableW(L"DL_SHOTS", d, 300) > 0; for (auto id : {"sticla", "flori"}) { auto t = find_theme(id); Canvas c(int(kLeaveW * 2), int(kLeaveH * 2), 2, t.font); c.fill({0, 0, kLeaveW, kLeaveH}, 0, t.bright ? 0xF7E8F2FF : 0x14202FFF); Ui u(c, t); int got = 0; bool on = false; LeaveView v; v.stay = [&] { got = 1; }; v.stop = [&] { got = 2; }; v.cancel = [&] { got = 3; }; v.set_autostart = [&](bool x) { on = x; }; build_leave(u, v);
    CHECK(u.press(ro::kLeaveStay) && got == 1); CHECK(u.press(ro::kLeaveStop) && got == 2); CHECK(u.press(ro::kCancel) && got == 3); CHECK(u.press(ro::kAutostart) && on); for (size_t i = 0; i < u.hots.size(); ++i) { auto& a = u.hots[i].r; CHECK(a.x >= 0 && a.y >= 0 && a.x + a.w <= kLeaveW && a.y + a.h <= kLeaveH); for (size_t k = i + 1; k < u.hots.size(); ++k) { auto& b = u.hots[k].r; CHECK(!(a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h)); } }
    if (save) save_png(std::filesystem::path(d) / (std::string("iesire-") + id + ".png"), c.pixels(), c.pw(), c.ph()); }
}
TEST(tray_shows_glucose) {
  const int64_t now = 1'790'000'000'000; Settings set; Snapshot s; s.source = FetchStatus::Ok; s.last24h = {{now - 60'000, 104, Trend::Flat}}; auto a = tray_text(s, set, false, now); CHECK(a.value == L"104"); CHECK(a.tip.find(L"104") != a.tip.npos && a.tip.find(ro::kTrayOn) != a.tip.npos && a.tip.size() < 128); set.mmol = true; CHECK(tray_text(s, set, false, now).value == format_value(104, true)); set.mmol = false;
  s.last24h[0].mgdl = 58; CHECK(tray_text(s, set, false, now).color == find_theme("").low); CHECK(tray_text(s, set, false, now + 16 * 60'000).value == L"–"); CHECK(tray_text(s, set, true, now).value == L"!"); set.bar.discreet = true; auto h = tray_text(s, set, false, now); CHECK(h.value == L"•" && h.tip.find(L"58") == h.tip.npos); CHECK(tray_text({}, Settings{}, false, now).value == L"–");
  for (int px : {16, 20, 24, 32, 48}) CHECK(draw_tray(a, px).size() == size_t(px * px)); wchar_t d[300]; if (!GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) SKIP(); Canvas c(640, 120, 1, L"Segoe UI"); c.fill({0, 0, 320, 120}, 0, 0x1F2937FF); c.fill({320, 0, 320, 120}, 0, 0xE6EDF5FF); set = {}; float x = 16; for (int side = 0; side < 2; ++side) for (int v : {104, 58, 312}) { s.last24h[0].mgdl = v; auto t = tray_text(s, set, false, now); auto p = draw_tray(t, 32); c.picture(p.data(), 32, 32, {x, 14, 32, 32}); p = draw_tray(t, 16); c.picture(p.data(), 16, 16, {x + 8, 70, 16, 16}); x += 100; if (v == 312) x = 336; } CHECK(save_png(std::filesystem::path(d) / "iconita-ceas.png", c.pixels(), 640, 120));
}
