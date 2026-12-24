// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "core/language.h"
#include "helpers.h"
#include "app/glass.h"
#include "app/pieces.h"
#include "core/demo.h"
#include "core/strings_ro.h"
#include "core/trend.h"
#include <windows.h>
#include <algorithm>
static const int64_t N = 1'790'000'000'000;
static Snapshot fake(int v = 142, double age = 2) { Snapshot s; s.last24h = {{N - at(age + 5), v + 4, Trend::Flat}, {N - at(age), v, Trend::Flat}}; s.fresh = freshness(s.last24h.back().t_ms, N); s.delta = -4; s.predict = 130; s.source = FetchStatus::Ok; return s; }
static PieceText t(PieceKind k, const Snapshot& s, Settings set = {}) { return piece_text(k, s, set, N); }
static bool has(const std::wstring& a, const std::wstring& b) { return a.find(b) != a.npos; }
TEST(piece_age) { if (speak_english()) SKIP(); CHECK(t(PieceKind::Age, fake()).main == L"acum 2 min"); CHECK(t(PieceKind::Age, fake(142, 12)).main == L"acum 12 min, date vechi"); }
TEST(piece_struck_at_15) { CHECK(!t(PieceKind::Value, fake(142, 14.9)).struck); CHECK(t(PieceKind::Value, fake(142, 15)).struck); }
TEST(piece_ages_even_if_guard_stops) { auto s = fake(142, 20); s.fresh = Freshness::Fresh; CHECK(t(PieceKind::Value, s).struck); CHECK(t(PieceKind::Predict15, s).main == ro::kUnavailable); }
TEST(piece_hide_stale_option) { if (speak_english()) SKIP(); Settings s; s.hide_stale_warning = true; CHECK(t(PieceKind::Age, fake(142, 12), s).main == L"acum 12 min"); CHECK(t(PieceKind::Value, fake(142, 16), s).struck); }
TEST(piece_missing_is_not_zero) { if (speak_english()) SKIP(); for (auto k : {PieceKind::Iob, PieceKind::Cob, PieceKind::Basal, PieceKind::LastDose, PieceKind::SensorAge, PieceKind::CannulaAge, PieceKind::InsulinAge, PieceKind::Reservoir}) { auto m = t(k, fake()).main; CHECK(has(m, L"indisponibil") && !has(m, L"0")); } }
TEST(piece_old_insulin_not_shown_as_current) { auto s = fake(142, 20); s.extras.iob_u = 2.1; CHECK(t(PieceKind::Iob, s).main == ro::kUnavailable); }
TEST(piece_predict) { CHECK(t(PieceKind::Predict15, fake()).main.starts_with(L"≈")); }
TEST(piece_mmol) { if (speak_english()) SKIP(); Settings s; s.mmol = true; CHECK(t(PieceKind::Value, fake(), s).main == L"7,9"); CHECK(t(PieceKind::Delta, fake(), s).main == L"−0,2 mmol/L"); CHECK(has(t(PieceKind::Predict15, fake(), s).main, L"7,2")); }
TEST(piece_no_readings) { Snapshot s; CHECK(t(PieceKind::Value, s).main == ro::kNoData); CHECK(t(PieceKind::Age, s).main == ro::kNever); }
TEST(piece_state_words) { if (speak_english()) SKIP(); CHECK(has(t(PieceKind::Value, fake(60)).label, L"sub")); CHECK(has(t(PieceKind::Value, fake(200)).label, L"peste")); CHECK(has(t(PieceKind::Value, fake()).label, L"în țintă")); }
TEST(piece_values) { if (speak_english()) SKIP(); auto s = fake(); s.extras.iob_u = 2.1; s.extras.basal_uh = .85; s.extras.last_dose_u = 4; s.extras.last_dose_ms = N; s.extras.sensor_ms = N - at(1440 * 6 + 240); CHECK(t(PieceKind::Iob, s).main == L"2,1 U"); CHECK(t(PieceKind::Basal, s).main == L"0,85 U/h"); CHECK(t(PieceKind::LastDose, s).main.starts_with(L"4 U, ")); CHECK(t(PieceKind::SensorAge, s).main == L"6 z 4 h"); }
TEST(piece_names_all) { for (int i = 0; i < kPieceKinds; ++i) CHECK(piece_name(PieceKind(i))[0] != 0); }
TEST(banner_says_what_is_wrong) { Settings s; s.widgets = default_layout(Therapy::Pens); auto& w = s.widgets[0]; CHECK(banner_text(w, fake(), s, {}).empty()); CHECK(has(banner_text(w, fake(), s, {false, true}), ro::kNoGuard)); s.alarms.very_low.on = false; CHECK(!banner_text(w, fake(), s, {}).empty()); auto d = fake(); d.demo = true; CHECK(has(banner_text(w, d, s, {}), L"DEMO")); s.alarms.very_low.on = true; auto k = fake(); k.source = FetchStatus::SecretRejected; CHECK(!banner_text(w, k, s, {}).empty()); }
static std::vector<uint32_t> draw(const Widget& w, const Snapshot& s, const Settings& set, Look l, const char* file, const std::vector<uint32_t>* glass = nullptr) { Canvas c(w.rc.w * 2, w.rc.h * 2, 2, find_theme(set.theme).font, glass ? glass->data() : nullptr); draw_widget(c, w, s, set, find_theme(set.theme), l, N); auto p = c.pixels(); wchar_t d[300]; if (file && GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) save_png(std::filesystem::path(d) / file, p, c.pw(), c.ph()); return p; }
TEST(widget_pictures) {
  for (auto th : {Therapy::Pens, Therapy::Pump, Therapy::None}) { Settings s; s.widgets = default_layout(th); auto r = demo_fetch("steady", N, N - 86'400'000, N); Snapshot n; n.last24h = r.readings; n.extras = r.extras; n.source = r.status; n.delta = delta5(n.last24h); n.predict = predict15(n.last24h, n.last24h.back().t_ms); n.fresh = Freshness::Fresh; int i = 0;
    for (auto& w : s.widgets) { auto bg = wallpaper_crop({w.rc.x * 2, w.rc.y * 2, w.rc.w * 2, w.rc.h * 2}); auto g = make_glass(bg, w.rc.w * 2, w.rc.h * 2, glass_style("clar", 30, 2)); auto f = "widget-" + std::to_string(int(th)) + "-" + std::to_string(i++) + ".png"; auto p = draw(w, n, s, {}, f.c_str(), &g); CHECK(p != g); } }
}
TEST(widget_discreet_shows_no_number) { Settings s; s.widgets = default_layout(Therapy::Pens); s.widgets[0].discreet = true; auto a = draw(s.widgets[0], fake(142), s, {true, false}, "widget-discret.png"), b = draw(s.widgets[0], fake(268), s, {true, false}, nullptr); CHECK(a == b); }
TEST(widget_every_piece_draws_at_any_size) { Settings s; for (int k = 0; k < kPieceKinds; ++k) for (auto wh : {std::pair{160, 80}, std::pair{900, 600}}) { Widget w; w.rc = {0, 0, wh.first, wh.second}; w.pieces = {{PieceKind(k), {0, 0, 1, 1}, {{"text", "Salut"}}}}; auto p = draw(w, fake(), s, {}, nullptr); CHECK(std::any_of(p.begin(), p.end(), [](auto x) { return x != 0; })); } }
TEST(pieces_say_when_the_clock_is_wrong) {
  const int64_t now = 1'790'000'000'000; Settings set; set.widgets = default_layout(Therapy::Pens); Snapshot s; s.source = FetchStatus::Ok; s.fresh = Freshness::Fresh; s.last24h = {{now - 60'000, 120, Trend::Flat}}; auto t = find_theme(""); auto line = [&] { for (auto& w : set.widgets) if (auto b = banner_text(w, s, set, {}); !b.empty()) return b; return std::wstring(); };
  CHECK(line().empty()); CHECK(glance(s, set, t, false, false, now).warn.empty()); s.clock = ClockState::Fixed; s.clock_off = -3'600'000; CHECK(line().find(ro::kClockWrong) == 0); auto g = glance(s, set, t, false, false, now); CHECK(g.warn == ro::kClockWord && !g.struck);
  s.clock = ClockState::Doubt; s.clock_off = 0; CHECK(line() == ro::kClockDoubt); g = glance(s, set, t, false, false, now); CHECK(g.struck && g.warn == ro::kClockWord); CHECK(piece_text(PieceKind::Value, s, set, now).struck);  // nu știm cât e de veche, deci e tăiată
}
