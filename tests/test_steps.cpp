// SPDX-License-Identifier: GPL-3.0-only
// Alarmele în trepte: cât de gravă e fiecare, cum crește dacă nu răspunde nimeni, ce se vede și ce se aude.
#include "check.h"
#include "helpers.h"
#include "app/backdrop.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include "core/trend.h"
#include "guard/alarm_window.h"
using enum AlarmKind;
static AlarmState after(std::vector<Reading> h, double wait_min, AlarmConfig c = {}) { AlarmEngine e(c); int64_t t0 = h.back().t_ms; AlarmState s; for (double m = 0; m <= wait_min + .001; m += .5) { auto g = h; g.back().t_ms = std::max(g.back().t_ms, t0 + at(m) - 60'000); s = e.tick(g, t0 + at(m)); } return s; }
static std::vector<Reading> flat(int v) { return series(0, 5, {v, v, v, v}); }
TEST(steps_level_of_each_alarm) {
  CHECK(after(flat(120), 0).level == 0); CHECK(after(flat(65), 0).level == 2); CHECK(after(flat(65), 5).level == 3); CHECK(after(flat(50), 0).level == 3); CHECK(after(flat(260), 0).level == 1); CHECK(after(flat(260), 10).level == 2); CHECK(after(flat(320), 0).level == 2); CHECK(after(flat(320), 15).level == 3);
}
TEST(steps_big_and_sudden_changes) {
  auto s = after(series(0, 5, {130, 118, 106, 94}), 0); CHECK(s.kind == FallingFast && s.level == 2);  // sub 70 în mai puțin de un sfert de oră
  s = after(series(0, 5, {140, 129, 118, 107}), 0); CHECK(s.kind == FallingFast && s.level == 1); CHECK(after(series(0, 5, {210, 195, 180, 165}), 0).kind == FallingFast);  // cădere bruscă, spusă de departe
  CHECK(after(series(0, 5, {330, 315, 300, 285}), 0).kind != FallingFast);  // coboară dintr-o valoare mare: e bine
  s = after(series(0, 5, {160, 178, 196, 214}), 0); CHECK(s.kind == RisingFast && s.level == 1); s = after(series(0, 5, {150, 178, 206, 234}), 0); CHECK(s.kind == RisingFast && s.level == 2); CHECK(after(series(0, 5, {90, 105, 120, 135}), 0).kind == None);  // după masă, încă în țintă
  AlarmConfig c; c.rising.on = false; CHECK(after(series(0, 5, {160, 178, 196, 214}), 0, c).kind == None); CHECK(after(series(0, 5, {210, 228, 246, 264}), 0).kind == High);
}
TEST(steps_what_is_seen_and_heard) {
  AlarmConfig c; auto look = [&](AlarmKind k, int level, int stage = 1) { return look_of({k, stage, 0, false, level}, c); };
  c.force = 1; CHECK(look(High, 1) == AlarmLook({false, 1, 1})); CHECK(look(Low, 2) == AlarmLook({false, 2, 2})); CHECK(look(VeryLow, 3) == AlarmLook({true, 3, 2})); CHECK(!look(NoData, 3).full);
  c.force = 2; CHECK(look(High, 1) == AlarmLook({false, 2, 2})); CHECK(look(Low, 2).full && look(VeryHigh, 2).full); CHECK(!look(NoData, 2).full);
  c.force = 0; CHECK(look(VeryLow, 3, 3) == AlarmLook({false, 2, 2})); CHECK(look(Low, 2, 1) == AlarmLook({})); CHECK(look(Low, 2, 2) == AlarmLook({false, 2, 0}));  // ca până acum
  c.force = 1; c.low.sound = false; CHECK(look(Low, 2).sound == 0 && look(Low, 2).edge == 2); CHECK(look_of({VeryLow, 3, 0, true, 3}, c) == AlarmLook({})); CHECK(look_of({}, c) == AlarmLook({}));
}
TEST(steps_snooze_then_back) { AlarmEngine e{AlarmConfig{}}; auto h = [&](double m) { return std::vector<Reading>{{at(m), 62, Trend::Flat}}; }; CHECK(e.tick(h(0), at(0)).level == 2); e.snooze(at(1)); CHECK(e.tick(h(10), at(10)).snoozed); auto s = e.tick(h(16), at(16.5)); CHECK(!s.snoozed && s.level == 3); }  // tot mică după amânare: treapta cea mai înaltă
TEST(steps_command_try) { auto c = decode_command(encode({Command::TryAlarm, 2, .45f})); CHECK(c && c->kind == Command::TryAlarm && c->force == 2 && std::abs(c->volume - .45f) < .01f); CHECK(encode({Command::Snooze}) == "{\"cmd\":\"snooze\"}"); }
static Snapshot scene(AlarmKind k, int level, std::initializer_list<int> v, bool low = false) { Snapshot s; int64_t t = 1'790'000'000'000; s.last24h = series(t - int64_t(v.size() - 1) * 300'000 - 60'000, 5, v); auto d = delta5(s.last24h); s.delta = d; s.last24h.back().trend = *d <= -13 ? Trend::DoubleDown : *d <= -8 ? Trend::SingleDown : *d < -4 ? Trend::FortyFiveDown : *d >= 13 ? Trend::DoubleUp : *d >= 8 ? Trend::SingleUp : *d > 4 ? Trend::FortyFiveUp : Trend::Flat; s.predict = predict15(s.last24h, t); s.fresh = Freshness::Fresh; s.source = FetchStatus::Ok; s.alarm = {k, 3, t, false, level}; if (low) { s.low = LowView{}; s.low->urgent = v.end()[-1] < 54; } return s; }
TEST(steps_full_panel_fits) {
  Settings set; for (bool mmol : {false, true}) for (auto& s : {scene(VeryLow, 3, {96, 84, 72, 60, 48}, true), scene(Low, 3, {80, 74, 69, 65, 62}, true), scene(VeryHigh, 3, {250, 270, 291, 312, 334})}) { set.mmol = mmol; auto t = card_text(s, set, SoundResult::Playing, 1'790'000'000'000); auto z = full_size(t); auto b = full_buttons(t); CHECK(b.size() == t.buttons.size()); for (auto& r : b) CHECK(r.x >= 0 && r.y >= 0 && r.x + r.w <= z.w && r.y + r.h <= z.h - 40); Canvas c(int(z.w), int(z.h), 1, L"Segoe UI"); draw_full(c, t, s, set, true); CHECK(c.measure(t.title, {34, 0, 750}) < z.w - 80); CHECK(c.measure(t.detail, {19, 0, 600}) < z.w - 120); for (size_t i = 0; i < b.size(); ++i) CHECK(c.measure(t.buttons[i].text, {19, 0, 750}) < b[i].w - 24); }
}
TEST(steps_colours) { Settings set; auto col = [&](Snapshot s) { return edge_color(card_text(s, set, SoundResult::Playing, 1'790'000'000'000), s); }; auto red = col(scene(Low, 2, {80, 74, 69, 65, 62}, true)), orange = col(scene(VeryHigh, 2, {250, 270, 291, 312, 334})), yellow = col(scene(High, 1, {240, 246, 251, 255, 258})); CHECK(red != orange && orange != yellow && red != yellow); CHECK(col(scene(VeryLow, 3, {96, 84, 72, 60, 48}, true)) == red); CHECK(col(scene(FallingFast, 2, {130, 118, 106, 94})) == orange); }
TEST(steps_pictures) {
  wchar_t d[300]; if (!GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) SKIP(); constexpr int W = 1920, H = 1200; Settings set; auto game = draw_backdrop("jucatori", W, H);
  auto work = [&](Canvas& c) { c.fill({0, 0, W, H}, 0, 0xE9EDF2FF); c.fill({0, 0, W, 56}, 0, 0x2B5FB8FF); c.fill({0, 56, W, 76}, 0, 0xF7F9FBFF); c.fill({360, 170, 1200, H}, 6, 0xFFFFFFFF); for (int i = 0; i < 22; ++i) c.fill({460, 240 + float(i) * 40, i % 7 == 6 ? 420.f : 1000.f - float(i * 37 % 90), 12}, 6, 0xB9C2CDFF); };
  struct { const char* f; Snapshot s; bool play; } v[] = {{"trepte-1-atentie.png", scene(RisingFast, 1, {160, 178, 196, 214}), false}, {"trepte-2-cade.png", scene(FallingFast, 2, {140, 130, 118, 106, 94}), true}, {"trepte-2-mica.png", scene(Low, 2, {80, 74, 69, 66, 64}, true), false}, {"trepte-3-foarte-mica.png", scene(VeryLow, 3, {96, 84, 72, 60, 48}, true), true}, {"trepte-3-foarte-mare.png", scene(VeryHigh, 3, {250, 270, 291, 312, 334}), false}};
  for (auto& q : v) {
    Canvas c(W, H, 1, L"Segoe UI Variable Display"); if (q.play) c.picture(game.data(), W, H, {0, 0, W, H}); else work(c); auto t = card_text(q.s, set, SoundResult::Playing, 1'790'000'000'000); auto look = look_of(q.s.alarm, set.alarms); auto e = edge_color(t, q.s); const float k = 1.25f;
    auto put = [&](RectF z, auto draw, float y) { Canvas p(int(z.w * k), int(z.h * k), k, L"Segoe UI Variable Display"); draw(p); auto px = p.pixels(); c.picture(px.data(), p.pw(), p.ph(), {(W - z.w * k) / 2, y < 0 ? (H - z.h * k) / 2 : y, z.w * k, z.h * k}); };
    if (look.full) c.fill({0, 0, W, H}, 0, (uint32_t(float(e >> 24) * .24f) << 24 | uint32_t(float(e >> 16 & 255) * .24f) << 16 | uint32_t(float(e >> 8 & 255) * .24f) << 8 | 226));
    int g = int((look.edge == 1 ? 18 : look.edge == 2 ? 40 : 64) * k); for (int i = 0; i < 4; ++i) { bool hz = i < 2; int w = hz ? W : g, h = hz ? g : H - 2 * g; Canvas p(w, h, 1, L"Segoe UI"); draw_edge(p, i, g, (look.edge == 1 ? 3 : look.edge == 2 ? 7 : 12) * k, e); auto px = p.pixels(); c.picture(px.data(), w, h, {i == 3 ? float(W - g) : 0.f, i == 1 ? float(H - g) : hz ? 0.f : float(g), float(w), float(h)}); }
    if (look.full) put(full_size(t), [&](Canvas& p) { draw_full(p, t, q.s, set, true); }, -1); else put(alarm_size(t), [&](Canvas& p) { draw_alarm(p, t, q.s, set); }, 0); CHECK(save_png(std::filesystem::path(d) / q.f, c.pixels(), W, H)); }
}
