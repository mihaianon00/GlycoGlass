// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/notch_view.h"
#include "core/demo.h"
#include "core/strings_ro.h"
#include "core/trend.h"
#include <algorithm>
static const int64_t N = 1'798'030'000'000;
struct NotchRig {
  Snapshot snap; Live live; Settings set; ClipStore clips; Shelf shelf{std::filesystem::temp_directory_path() / L"dl_notch_raft.json"}; Icons files; NotchState st; NotchActions a; std::wstring log;
  NotchRig() {
    auto r = demo_fetch("steady", N, N - 86'400'000, N); snap.last24h = r.readings; snap.extras = r.extras; snap.source = r.status; snap.delta = delta5(snap.last24h); snap.predict = predict15(snap.last24h); live.snap = &snap; live.now = N; live.sys = {82, 18, 46, 40, false, false, true, true, 181, 512, L"Acasă"}; live.media.any = live.media.playing = true; live.media.title = L"Radio România"; live.media.artist = L"Muzică de seară"; shelf.clear();
    auto n = [this](const wchar_t* w) { return [this, w](int i) { log += w + std::to_wstring(i) + L";"; }; }; auto z = [this](const wchar_t* w) { return [this, w] { log += std::wstring(w) + L";"; }; };
    a = {n(L"media"), n(L"copy"), n(L"forget"), n(L"open"), n(L"off"), n(L"min"), n(L"vol"), n(L"bri"), z(L"timer"), z(L"reset"), z(L"awake"), z(L"mute"), z(L"clearc"), z(L"clears"), z(L"style"), z(L"ai"), z(L"refresh"), z(L"opened"), [this](const wchar_t* u) { log += std::wstring(u) + L";"; }, [this](size_t i) { log += L"drag" + std::to_wstring(i) + L";"; }}; }
  NotchData data() { return {live, set, clips, shelf, files}; }
  bool press(const std::wstring& n) { Canvas c(int(kNotchW), int(kNotchH), 1, find_theme("").font); Ui u(c, find_theme("")); build_notch(u, data(), st, a); return u.press(n); }
  void save(const char* n) { wchar_t d[300]; if (!GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) return; Canvas c(1800, 804, 2, find_theme("").font); Ui u(c, find_theme(""), -1, 3); build_notch(u, data(), st, a); auto px = c.pixels(); save_png(std::filesystem::path(d) / n, px, 1800, 804); }
};
TEST(notch_rules) {
  NotchRules r; CHECK(r.shape() == NotchShape::Full); r.covered = true; CHECK(r.shape() == NotchShape::Small); r.over = NotchOver::Hidden; CHECK(r.shape() == NotchShape::Hidden); r.over = NotchOver::Full; CHECK(r.shape() == NotchShape::Full); r.open = true; CHECK(r.shape() == NotchShape::Open); r.alarm = true; CHECK(r.shape() == NotchShape::Hidden); r.alarm = false; r.full_screen = true; CHECK(r.shape() == NotchShape::Hidden); r = {}; r.on = false; r.open = true; CHECK(r.shape() == NotchShape::Hidden); }
TEST(notch_every_tab_builds_and_switches) { NotchRig r; for (int i = 0; i < kNotchTabs; ++i) { CHECK(r.press(ro::kNotchTab[i])); CHECK(int(r.st.tab) == i); } r.set.notch.tabs = {NotchTab::Today}; CHECK(!r.press(ro::kNotchTab[0])); CHECK(r.st.tab == NotchTab::Today); r.set.notch.tabs.clear(); r.press(L""); CHECK(r.st.tab == NotchTab::Now); }
TEST(notch_buttons_do_their_job) { NotchRig r; r.clips.add(L"unu"); r.shelf.add({L"C:\\x.txt"}); CHECK(r.press(ro::kPlay)); CHECK(r.press(ro::kNext)); CHECK(r.press(L"copiat 0")); CHECK(r.press(L"fișier 0")); CHECK(r.press(ro::kStartTimer)); CHECK(r.press(ro::kPlus)); CHECK(r.press(ro::kAwake)); CHECK(r.press(speak_english() ? L"Assistant" : L"Asistent")); CHECK(r.press(ro::kStyle)); CHECK(r.log == L"media1;media2;copy0;open0;timer;min30;awake;ai;style;"); r.set.assistant.on = false; CHECK(!r.press(L"MARVIN")); CHECK(r.press(ro::kKeepOpen)); CHECK(r.st.pinned); r.log.clear(); r.st.tab = NotchTab::Control; CHECK(r.press(L"Bluetooth")); CHECK(r.log == L"ms-settings:bluetooth;"); }
TEST(notch_scroll_stays_in_range) { NotchRig r; r.st.tab = NotchTab::Copied; for (int i = 0; i < 30; ++i) r.clips.add(L"text " + std::to_wstring(i)); r.st.scroll = 99; r.press(L""); CHECK(r.st.scroll == 9); CHECK(r.press(L"copiat 29")); r.st.scroll = -4; r.press(L""); CHECK(r.st.scroll == 0); }
TEST(notch_sizes) { NotchRig r; auto f = notch_size(NotchShape::Full, r.data(), L""), s = notch_size(NotchShape::Small, r.data(), L""), o = notch_size(NotchShape::Open, r.data(), L""); CHECK(f.cx > s.cx && f.cy > s.cy); CHECK(o.cx == 900 && o.cy == 402); CHECK(notch_size(NotchShape::Full, r.data(), std::wstring(300, L'x')).cx <= 520); }
TEST(notch_month) { auto g = month_grid(2026, 12); CHECK(g[0] == 0 && g[1] == 1); CHECK(g[31] == 31 && g[32] == 0); auto f = month_grid(2028, 2); CHECK(*std::max_element(f.begin(), f.end()) == 29); auto m = month_grid(2027, 2); CHECK(m[0] == 1); CHECK(m[27] == 28 && m[28] == 0); for (int y = 2024; y < 2030; ++y) for (int k = 1; k <= 12; ++k) { auto v = month_grid(y, k); SYSTEMTIME t{WORD(y), WORD(k), 0, 1}; FILETIME q; SystemTimeToFileTime(&t, &q); FileTimeToSystemTime(&q, &t); CHECK(v[size_t((t.wDayOfWeek + 6) % 7)] == 1); } }
TEST(notch_without_data) { NotchRig r; Snapshot e; r.live.snap = &e; r.live.media = {}; r.live.sys = {}; for (int i = 0; i < kNotchTabs; ++i) { r.st.tab = NotchTab(i); r.press(L""); } for (auto s : {NotchShape::Small, NotchShape::Full}) { auto z = notch_size(s, r.data(), L""); Canvas c(z.cx, z.cy, 1, find_theme("").font); Ui u(c, find_theme("")); draw_notch_closed(u, s, r.data(), L""); CHECK(u.hots.empty()); } }
TEST(notch_pictures) {
  NotchRig r; r.clips.add(L"Lista pentru cumpărături"); r.clips.add(L"#23D3C0"); r.clips.add(L"Întâlnire joi la ora 10"); r.clips.add(L"https://vremea.ro/prognoza"); wchar_t w[MAX_PATH]; GetWindowsDirectoryW(w, MAX_PATH); for (auto p : {L"\\explorer.exe", L"\\win.ini", L"\\notepad.exe"}) { auto f = std::wstring(w) + p; r.shelf.add({f}); r.files[f] = app_icon(f, nullptr, 96); } r.live.timer.toggle(N - at(7)); static const char* n[] = {"notch-acum.png", "notch-raft.png", "notch-copiate.png", "notch-azi.png", "notch-control.png"}; r.st.brightness = 68; for (int i = 0; i < kNotchTabs; ++i) { r.st.tab = NotchTab(i); r.save(n[i]); }
  wchar_t d[300]; int k = 0; for (auto s : {NotchShape::Full, NotchShape::Small}) { auto z = notch_size(s, r.data(), L""); Canvas c(z.cx * 2, z.cy * 2, 2, find_theme("").font); Ui u(c, find_theme("")); draw_notch_closed(u, s, r.data(), L""); auto px = c.pixels(); CHECK(px.size() == size_t(z.cx) * z.cy * 4); if (GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) save_png(std::filesystem::path(d) / (k++ ? "notch-mic.png" : "notch-inchis.png"), px, z.cx * 2, z.cy * 2); } }
#include "app/notch.h"
TEST(notch_clipboard_formats) {  // nu atinge clipboardul adevărat: numai regula
  CHECK(!clip_private({L"Rich Text Format"}, {})); CHECK(clip_private({L"Rich Text Format", L"ExcludeClipboardContentFromMonitorProcessing"}, 1u)); }
