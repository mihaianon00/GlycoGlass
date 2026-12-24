// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/backdrop.h"
#include "app/game_strip.h"
#include "app/notch_skin.h"
#include "app/notch_view.h"
#include "app/play_pieces.h"
#include "app/stats_row.h"
#include "core/season.h"
#include "core/strings_ro.h"
static SysInfo machine() { SysInfo y; y.battery = 82; y.cpu = 34; y.mem = 61; y.gpu = 52; y.volume = 40; y.wifi = y.online = true; y.disk_gb = 181; y.disk_all = 476; return y; }
TEST(stats_only_what_is_known) { SysInfo none; CHECK(stat_cells(none, true).empty()); auto v = stat_cells(machine(), true); CHECK(v.size() == 5 && v[0].value == L"34%" && v[3].value == L"181 GB" && v[4].value == L"82%"); CHECK(stat_cells(machine(), false).size() == 4); auto y = machine(); y.cpu = 99; y.battery = 12; y.disk_gb = 9; v = stat_cells(y, true); CHECK(v[0].warn && v[3].warn && v[4].warn && !v[1].warn); y.charging = true; CHECK(!stat_cells(y, true)[4].warn); CHECK(stat_signature(y, true) != stat_signature(machine(), true)); }
TEST(stats_width_is_steady) { Canvas c(8, 8, 1, L"Segoe UI"); auto y = machine(); float w = stats_width(c, stat_cells(y, true)); y.cpu = 5; y.gpu = 100; CHECK(std::fabs(stats_width(c, stat_cells(y, true)) - w) < .01f); CHECK(w < 380); }  // bara nu tresare când se schimbă cifrele
TEST(stats_in_the_middle_bar_and_in_game) {
  Settings s; s.widgets = default_layout(Therapy::Pens); s.theme = "jucatori"; s.fx.holidays = false; CHECK(notch_stats(s)); s.game.stats = false; CHECK(!notch_stats(s)); s.game.stats = true; s.theme = "sticla"; CHECK(!notch_stats(s)); s.theme = "jucatori"; TmpDir q; s.game.stats = false; CHECK(save_settings(q.p, s) && !load_settings(q.p).game.stats); s.game.stats = true;
  int64_t now = 1'790'000'000'000; Snapshot n; for (int i = 48; i >= 0; --i) n.last24h.push_back({now - i * 300'000 - 60'000, 130 + i % 9, Trend::Flat}); n.last24h.back().mgdl = 142; Live l; l.snap = &n; l.now = now; l.sys = machine(); for (int i = 0; i <= 288; ++i) l.play.tick(true, now - (288 - i) * 15'000); ClipStore clips; Shelf shelf{q.p / L"raft.json"}; Icons files; NotchData d{l, s, clips, shelf, files};
  auto off = s; off.game.stats = false; NotchData e{l, off, clips, shelf, files}; for (auto k : {NotchShape::Full, NotchShape::Small}) { auto a = notch_size(k, d, L""), b = notch_size(k, e, L""); CHECK(a.cy == b.cy + int(kStatsH) && a.cx >= b.cx && a.cx < 480); } CHECK(notch_size(NotchShape::Open, d, L"").cy == notch_size(NotchShape::Open, e, L"").cy); auto t = theme_of(s); auto g = glance(n, s, t, false, false, now); Canvas m(4, 4, 1, t.font); float w = strip_width(m, g, l, L"", true), hh = strip_height(l, true); CHECK(hh < 50 && w < 460 && strip_height(l, false) == kStripH);
  wchar_t f[300]; if (!GetEnvironmentVariableW(L"DL_SHOTS", f, 300)) SKIP(); const float z = 2; auto pic = [&](NotchShape k) { auto a = notch_size(k, d, L""); Canvas c(int(a.cx * z), int(a.cy * z), z, t.font); Ui u(c, notch_look(s)); draw_notch_closed(u, k, d, L""); return Picture{int(a.cx * z), int(a.cy * z), c.pixels()}; }; Canvas b(int(w * z), int(hh * z), z, t.font); draw_strip(b, g, l, t, L"", true); Picture game{int(w * z), int(hh * z), b.pixels()};
  auto wall = draw_backdrop("jucatori", 1700, 900); Canvas all(1700, 900, 1, L"Segoe UI", wall.data()); float y = 0; int k = 0; for (auto& [p, name] : {std::pair{pic(NotchShape::Full), T(L"1. Pe birou", L"1. On the desktop")}, {pic(NotchShape::Small), T(L"2. Peste un program sau un joc în fereastră", L"2. Over a program or a windowed game")}, {game, T(L"3. În jocul pe tot ecranul", L"3. In a full-screen game")}}) { all.text(name, {60, y + 30, 640, 60}, {26, 0xFFFFFFFF, 650}); all.picture(p.px.data(), p.w, p.h, {720, y + (k == 2 ? 24.f : 0.f), float(p.w), float(p.h)}); y += 290; ++k; all.line({0, y - 20}, {1700, y - 20}, 0xFFFFFF50, 1); } CHECK(save_png(std::filesystem::path(f) / "stare-jucatori.png", all.pixels(), 1700, 900)); }
