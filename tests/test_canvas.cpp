// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "app/icon_tile.h"
#include "core/safely.h"
#include <windows.h>
#include <objbase.h>
#include <winrt/base.h>
#include <atomic>
#include <thread>
#include "core/demo.h"
#include "core/strings_ro.h"
#include "core/trend.h"
#include "guard/alarm_window.h"
#include <algorithm>
TEST(canvas_empty_is_transparent) { Canvas c(20, 10, 1, L"Segoe UI"); auto p = c.pixels(); CHECK(p.size() == 200 && std::all_of(p.begin(), p.end(), [](auto x) { return x == 0; })); }
TEST(canvas_fill_color_and_scale) { Canvas c(40, 40, 2, L"Segoe UI"); CHECK(approx(c.w(), 20)); c.fill({0, 0, 20, 20}, 0, 0xFF8000FF); auto p = c.pixels(); CHECK(p[20 * 40 + 20] == 0xFFFF8000); }
TEST(canvas_keeps_background) { std::vector<uint32_t> bg(100, 0xFF112233); Canvas c(10, 10, 1, L"Segoe UI", bg.data()); CHECK(c.pixels()[55] == 0xFF112233); }
TEST(canvas_text_draws) { Canvas c(200, 40, 1, L"Segoe UI Variable Display"); c.text(L"ăîșțâ 142", {0, 0, 200, 40}, {}); auto p = c.pixels(); CHECK(std::count_if(p.begin(), p.end(), [](auto x) { return x != 0; }) > 100); CHECK(c.measure(L"abc", {}) > 10); }
static Snapshot demo(const char* n, AlarmKind k, int stage) { int64_t t = 1'790'000'000'000; auto r = demo_fetch(n, t, t - 86'400'000, t); Snapshot s; s.last24h = r.readings; s.extras = r.extras; s.fresh = freshness(s.last24h.back().t_ms, t); s.delta = delta5(s.last24h); s.predict = predict15(s.last24h, t); s.source = FetchStatus::Ok; s.alarm = {k, stage, t, false}; s.demo = true; if (k >= AlarmKind::Low) s.low = LowView{LowStep::TakeCarbs, 0, 1, s.last24h.back().mgdl < 54}; return s; }
// Cu DL_SHOTS=folder salvează imaginile, ca să le vedem.
static bool shot(const char* name, const Snapshot& s, SoundResult r = SoundResult::Playing) {
  Settings set; auto t = card_text(s, set, r, 1'790'000'000'000); auto z = alarm_size(t); Canvas c(int(z.w * 2), int(z.h * 2), 2, L"Segoe UI Variable Display"); draw_alarm(c, t, s, set); auto px = c.pixels(); wchar_t d[300]; if (GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) save_png(std::filesystem::path(d) / name, px, c.pw(), c.ph());
  return std::count_if(px.begin(), px.end(), [](auto x) { return (x & 0xFFFFFF) != 0x03060B && x; }) > 2000;
}
TEST(alarm_pictures) {
  CHECK(shot("alarma-scazuta.png", demo("low", AlarmKind::Low, 3))); CHECK(shot("alarma-foarte-scazuta.png", demo("very_low", AlarmKind::VeryLow, 3), SoundResult::NoDevice)); CHECK(shot("alarma-scade.png", demo("falling", AlarmKind::FallingFast, 2))); CHECK(shot("alarma-ridicata.png", demo("high", AlarmKind::High, 1)));
  auto o = demo("old", AlarmKind::NoData, 1); o.source = FetchStatus::Offline; CHECK(shot("alarma-fara-date.png", o)); auto w = demo("very_low", AlarmKind::VeryLow, 3); w.alarm.snoozed = true; w.low = LowView{LowStep::Waiting, 700, 1, true}; CHECK(shot("alarma-asteapta.png", w));
}
TEST(canvas_picture_and_arc) { uint32_t px[4] = {0xFFFF0000, 0xFFFF0000, 0xFFFF0000, 0xFFFF0000}; Canvas c(40, 40, 1, L"Segoe UI"); c.picture(px, 2, 2, {10, 10, 20, 20}); auto v = c.pixels(); CHECK(v[20 * 40 + 20] == 0xFFFF0000); CHECK(v[0] == 0); Canvas r(40, 40, 1, L"Segoe UI"); r.picture(px, 2, 2, {0, 0, 40, 40}, 1, 20); v = r.pixels(); CHECK(v[20 * 40 + 20] == 0xFFFF0000); CHECK(v[0] == 0); Canvas a(40, 40, 1, L"Segoe UI"); a.arc({20, 20}, 15, 0, .25f, 0xFFFFFFFF, 4); v = a.pixels(); CHECK(v[9 * 40 + 30] >> 24 > 200); CHECK(v[30 * 40 + 9] == 0); Canvas z(40, 40, 1, L"Segoe UI"); z.picture(nullptr, 0, 0, {0, 0, 9, 9}); z.arc({20, 20}, 15, 0, 0, 0xFFFFFFFF, 4); v = z.pixels(); CHECK(v[9 * 40 + 30] == 0); }
TEST(canvas_icon_font) { Canvas c(40, 40, 1, L"Segoe UI"); c.glyph(0xE767, {0, 0, 40, 40}, 24, 0xFFFFFFFF); int n = 0; for (auto x : c.pixels()) n += x != 0; CHECK(n > 40); }
TEST(canvas_rest_changes_nothing) {  // și un desen început înainte se termină bine
  auto one = [] { Canvas c(80, 60, 2, L"Segoe UI"); c.fill({2, 2, 30, 20}, 6, 0x33AAFFFF); c.text(L"142", {4, 2, 36, 20}, {14, 0xFFFFFFFF, 700}); c.glyph(0xE701, {20, 10, 16, 16}, 12, 0xFFFFFFFF); return c.pixels(); }; auto a = one(); Canvas half(80, 60, 2, L"Segoe UI"); half.fill({2, 2, 30, 20}, 6, 0x33AAFFFF); rest_canvas(); half.text(L"142", {4, 2, 36, 20}, {14, 0xFFFFFFFF, 700}); half.glyph(0xE701, {20, 10, 16, 16}, 12, 0xFFFFFFFF); Canvas in(20, 20, 2, L"Segoe UI"); in.fill({0, 0, 10, 10}, 0, 0xFF0000FF); CHECK(half.pixels() == a); CHECK(one() == a); rest_canvas(); rest_canvas(); CHECK(canvas_idle() == -1); CHECK(one() == a); CHECK(canvas_idle() >= 0 && canvas_idle() < 5000); }
TEST(canvas_many_threads_at_once) {  // căderea din 23 decembrie: iconițele fișierelor, desenate de mai multe fire, cu fabrica de desen schimbată între timp
  std::atomic<int> bad = 0, done = 0; std::atomic<long> code = 0; std::atomic<bool> stop = false; std::vector<std::thread> v; Picture p; p.w = p.h = 48; p.px.assign(48 * 48, 0xFF3366CC);
  for (int t = 0; t < 6; ++t) v.emplace_back([&] { (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); while (!stop) { try { auto q = tile_icon(p, 66); ++done; if (q.empty()) ++bad; } catch (winrt::hresult_error const& e) { ++bad; code = e.code(); } } CoUninitialize(); });
  for (int i = 0; i < 120; ++i) { try { Canvas c(900, 600, 1, L"Segoe UI"); c.fill({0, 0, 900, 600}, 20, 0x224466FF); c.text(L"Fișiere", {20, 20, 300, 40}, {20, 0xFFFFFFFF, 600}); CHECK(c.pixels().size() == 540000); } catch (winrt::hresult_error const& e) { ++bad; code = e.code(); } if (i % 3 == 0) rest_canvas(); Sleep(8); }
  stop = true; for (auto& t : v) t.join(); printf("  %d desene, %d picate, cod %08lX\n", done.load(), bad.load(), (unsigned long)code.load()); CHECK(bad == 0); }
TEST(canvas_error_stays_in_its_thread) { CHECK(!safely([] { winrt::throw_hresult(HRESULT(0x88982F0D)); })); CHECK(!safely([] { throw std::runtime_error("x"); })); int n = 0; CHECK(safely([&] { ++n; }) && n == 1); int k = 0; CHECK(when_free([&] { return ++k < 4 ? HRESULT(0x88982F0D) : S_OK; }) == S_OK && k == 4); k = 0; CHECK(when_free([&] { ++k; return HRESULT(0x88982F0D); }, 3) != S_OK && k == 4); k = 0; CHECK(when_free([&] { ++k; return E_FAIL; }) == E_FAIL && k == 1); }
