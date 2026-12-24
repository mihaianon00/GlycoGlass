// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include <filesystem>
#include <fstream>
#include "app/bar_view.h"
#include "app/control_view.h"
#include "core/strings_ro.h"
#include "core/trend.h"
#include "helpers.h"
static const int64_t N = 1'798'000'000'000;
struct CtlRig {
  Snapshot snap; Live live; Settings set; ControlState st; std::wstring log; ControlActions a;
  CtlRig() {
    live.snap = &snap; live.now = N; live.sys = {82, 18, 46, 40, false, false, true, true, 181, 512, L"Acasă"}; live.radio = {1, 0}; st.brightness = 66; live.notices = std::make_shared<Notices>(Notices{{7, L"WhatsApp", L"wa", L"Ana", L"Ajung la șapte", N - at(12)}, {8, L"", L"", L"Calendar", L"Întâlnire joi, ora 10", N - at(90)}, {9, L"WhatsApp", L"wa", L"Andrei", L"Bine", N - 26 * 3'600'000}});
    a.radio = [this](RadioKey k, bool on) { log += (k == RadioKey::Wifi ? L"wifi" : L"bt") + std::wstring(on ? L"+" : L"-"); }; a.uri = [this](const wchar_t* u) { log += u; }; a.volume = [this](int v) { log += L"v" + std::to_wstring(v); }; a.brightness = [this](int v) { log += L"b" + std::to_wstring(v); }; a.open_notice = [this](int i) { log += L"o" + std::to_wstring(i); }; a.drop_notice = [this](int i) { log += L"d" + std::to_wstring(i); };
    a.mute = [this] { log += L"mut"; }; a.awake = [this] { log += L"treaz"; }; a.clear_notices = [this] { log += L"tot"; }; a.settings = [this] { log += L"setari"; }; a.keep_wifi = [this] { log += L"pastrez"; }; a.cut_wifi = [this] { log += L"tai"; }; }
  ControlData data() { return {live, set, st}; }
  template <class F> auto ui(F f) { auto z = control_size(data()); auto t = find_theme(""); Canvas c(z.cx, z.cy, 1, t.font); Ui u(c, t); build_control(u, data(), a); return f(u); }
  std::wstring press(const std::wstring& n) { log.clear(); if (!ui([&](Ui& u) { return u.press(n); })) return L"lipsește"; return log; }
  void save(const char* n) { wchar_t d[300]; if (!GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) return; auto z = control_size(data()); auto t = find_theme(""); Canvas c(z.cx * 2, z.cy * 2, 2, t.font); c.fill({0, 0, c.w(), c.h()}, 26, 0x12263CFF); Ui u(c, t); build_control(u, data(), a); save_png(std::filesystem::path(d) / n, c.pixels(), z.cx * 2, z.cy * 2); }
};
TEST(control_buttons) { CtlRig r; CHECK(r.press(ro::kWifiName) == L"wifi-"); CHECK(r.press(ro::kBtName) == L"bt+"); CHECK(r.press(ro::kMuteWord) == L"mut"); CHECK(r.press(ro::kAwake) == L"treaz"); CHECK(r.press(ro::kOurSettings) == L"setari"); CHECK(r.press(L"notificare 1") == L"o1"); CHECK(r.press(L"șterge 0") == L"d0"); CHECK(r.press(ro::kClearAll) == L"tot"); r.log.clear(); CHECK(r.ui([](Ui& u) { return u.slide(ro::kSoundWord, 55) && u.slide(ro::kBrightness, 20); })); CHECK(r.log == L"v55b20"); r.live.radio = {}; CHECK(r.press(ro::kBtName) == L"ms-settings:bluetooth"); }
TEST(control_without_battery) { CtlRig r; r.save("centru-laptop.png"); r.live.sys.battery = -1; CHECK(r.press(ro::kMuteWord) == L"mut"); r.save("centru-birou.png"); }
TEST(control_wifi_off_is_asked) {  // fără internet nu mai vin glicemiile
  SysInfo s; s.wifi = s.online = true; CHECK(wifi_needs_ask(s, RadioKey::Wifi, false)); CHECK(!wifi_needs_ask(s, RadioKey::Wifi, true)); CHECK(!wifi_needs_ask(s, RadioKey::Bluetooth, false)); s.wifi = false; CHECK(!wifi_needs_ask(s, RadioKey::Wifi, false)); s.online = false; CHECK(wifi_needs_ask(s, RadioKey::Wifi, false)); CtlRig r; r.st.ask_wifi = true; CHECK(r.press(ro::kWifiKeep) == L"pastrez"); CHECK(r.press(ro::kWifiCut) == L"tai"); CHECK(r.press(ro::kWifiName) == L"lipsește"); }
TEST(control_notices_states) { CtlRig r; auto big = control_size(r.data()).cy; r.live.notices = std::make_shared<Notices>(); CHECK(control_size(r.data()).cy < big); CHECK(r.press(ro::kClearAll) == L"lipsește"); r.live.notices = nullptr; CHECK(r.press(L"notificare 0") == L"lipsește"); r = {}; }
TEST(control_everything_inside) { CtlRig r; Notices v(12); for (size_t i = 0; i < 12; ++i) v[i] = {uint32_t(i), L"A", L"a", std::wstring(80, L'w'), std::wstring(160, L'w'), N}; r.live.notices = std::make_shared<Notices>(v); auto z = control_size(r.data()); CHECK(z.cy < 820); r.ui([&](Ui& u) { for (auto& h : u.hots) { CHECK(h.r.x >= 0 && h.r.x + h.r.w <= z.cx + .1f); CHECK(h.r.y >= 0 && h.r.y + h.r.h <= z.cy + .1f); } return true; }); }
TEST(control_badges) { auto m = count_by_app({{1, L"", L"wa"}, {2, L"", L"wa"}, {3, L"", L""}}); CHECK(m.size() == 1 && m[L"wa"] == 2); CHECK(badge_text(3) == L"3"); CHECK(badge_text(40) == L"9+"); CHECK(notice_time(N, N) == clock_hm(N)); CHECK(notice_time(N - 86'400'000, N) == ro::kYesterday);
  Snapshot s; Live l; l.snap = &s; l.now = N; Settings set; std::vector<BarApp> a(1); a[0].target = L"t"; auto sig = [&] { return bar_signature(plan_bar(set, a, l, 1536), a, l, set); }; auto x = sig(); a[0].badge = 2; CHECK(sig() != x); }
TEST(control_cell_in_bar) { Snapshot s; Live l; l.snap = &s; Settings set; auto has = [&] { auto p = plan_bar(set, {}, l, 1536); for (auto& c : p.cells) if (c.kind == CellKind::Control) return true; return false; }; CHECK(has()); set.bar.control = false; CHECK(!has()); }
TEST(control_pictures) { CtlRig r; r.save("centru.png"); r.st.ask_wifi = true; r.save("centru-wifi.png"); CHECK(true); }
TEST(control_notices_travel_whole) { Notices v{{5, L"Știri", L"a!b", L"Titlu\tcu tab", L"rând\nnou", 123456789012}, {6, L"", L"", L"x", L"", 1}}; auto q = unpack_notices(pack_notices(v)); CHECK(q.has_value()); if (q && q->size() == 2) { CHECK((*q)[0].app == L"Știri" && (*q)[0].ms == 123456789012); CHECK((*q)[0].title == L"Titlu cu tab" && (*q)[0].text == L"rând nou"); CHECK((*q)[1].text.empty()); } else CHECK(false); CHECK(!unpack_notices(pack_notices({}))); CHECK(!unpack_notices("")); CHECK(unpack_notices("da\n1\t2\tabc\n\n\t\t\t\t\t\n")->size() == 1); }
TEST(control_notices_follow_the_desktop_too) {  // cu barele ascunse, „Mesaje” de pe cadran rămânea cu numărul vechi, iar după modul Windows scria „Oprit”
  CHECK(notices_due(true, true, 30'000)); CHECK(!notices_due(false, true, 90'000)); CHECK(!notices_due(true, false, 90'000)); CHECK(!notices_due(true, true, 29'999));
  std::ifstream f(std::filesystem::path(SRC_DIR) / "src" / "app" / "main.cpp", std::ios::binary); std::string x((std::istreambuf_iterator<char>(f)), {}); auto at = x.find("void notices(bool now"); CHECK(at != x.npos); auto body = x.substr(at, 1200); CHECK(body.find("notice_stamp = 0") != body.npos); CHECK(body.find("!ws.empty()") != body.npos); }
