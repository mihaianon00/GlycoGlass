// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "core/trend.h"
static std::optional<int> soon(const std::vector<Reading>& h) { return predict15(h, h.back().t_ms); }  // estimarea din clipa ultimei valori
TEST(delta_five_min_sensor) { CHECK(delta5(series(0, 5, {150, 146, 142})) == -4); }
TEST(delta_one_min_sensor) { CHECK(delta5(series(0, 1, {150, 149, 148, 147, 146, 145})) == -5); }
TEST(delta_none_after_gap) { CHECK(!delta5(series(0, 20, {150, 142}))); CHECK(!delta5({})); }
TEST(slope_simple) { auto s = slope_per_min(series(0, 5, {120, 110, 100}), 15); CHECK(s && approx(*s, -2.0)); }
TEST(predict_line) { CHECK(soon(series(0, 5, {150, 145, 140, 135})) == 120); }
TEST(predict_needs_three) { CHECK(!soon(series(0, 5, {150, 145}))); }
TEST(predict_stops_at_gap) { auto a = series(0, 5, {300, 300, 300}); append(a, series(40 * 60000, 5, {100, 100, 100})); CHECK(soon(a) == 100); }
TEST(predict_is_limited) { CHECK(soon(series(0, 5, {120, 80, 40})) == 20); CHECK(soon(series(0, 5, {300, 400, 500})) == 500); }
TEST(stats_bounds_inclusive) {
  auto s = day_stats(series(0, 5, {69, 70, 180, 181}), 70, 180); CHECK(s.has_value()); if (!s) return;
  CHECK(s->in_range_pct == 50); CHECK(s->below_pct == 25); CHECK(s->above_pct == 25); CHECK(s->mean == 125);
}
TEST(stats_empty) { CHECK(!day_stats({}, 70, 180)); }
TEST(predict_follows_a_new_fall) {  // urcase, apoi scade cu 13 la 5 minute: estimarea nu are voie să liniștească
  auto h = series(0, 5, {100, 110, 122, 133, 142, 149, 150, 137, 124, 111, 98}); auto p = soon(h); CHECK(p && *p <= 65 && *p >= 50);
}
static std::vector<Reading> pts(std::initializer_list<std::pair<double, int>> v) { std::vector<Reading> r; for (auto [m, g] : v) r.push_back({at(m), g, Trend::Unknown}); return r; }
TEST(predict_counts_from_now) {  // „peste 15 minute” înseamnă de acum, nu de la ultima valoare
  auto h = series(0, 5, {150, 140, 130, 120}); CHECK(predict15(h, at(15)) == 90); CHECK(predict15(h, at(20)) == 80); CHECK(predict15(h, at(24.9)) == 70); CHECK(!predict15(h, at(25))); CHECK(!predict15(h, at(12)));
}
TEST(predict_keeps_quiet_when_it_turns) {  // tocmai s-a schimbat sensul: orice linie dreaptă ar minți
  CHECK(!soon(series(0, 5, {100, 120, 140, 130, 110}))); CHECK(!soon(series(0, 5, {140, 110, 80, 85, 100}))); CHECK(!soon(series(0, 5, {120, 130, 140, 150, 146}))); CHECK(!soon(series(0, 5, {180, 170, 160, 150, 155})));
}
TEST(predict_keeps_quiet_on_noise) { CHECK(!soon(series(0, 5, {120, 120, 120, 120, 60}))); CHECK(!soon(series(0, 5, {120, 120, 60, 120, 120}))); CHECK(!soon(series(0, 5, {120, 120, 118, 70, 62}))); CHECK(soon(series(0, 5, {120, 122, 119, 121, 120}))); }
TEST(predict_does_not_jump_at_the_edge) {  // o valoare care iese din calcul nu mută estimarea dintr-odată
  auto a = predict15(pts({{0, 122}, {5, 110}, {10, 106}, {15, 101}, {20, 96}}), at(24.8)), b = predict15(pts({{-.4, 122}, {5, 110}, {10, 106}, {15, 101}, {20, 96}}), at(24.8)); CHECK(a && b && std::abs(*a - *b) <= 1);
  int last = 0; for (double x = -6; x <= -4; x += .02) { auto p = soon(pts({{x, 128}, {5, 110}, {10, 105}, {15, 100}, {20, 95}})); CHECK(p.has_value()); if (!p) return; if (last) CHECK(std::abs(*p - last) <= 1); last = *p; }
}
TEST(predict_never_above_a_clear_fall) {  // ultimele două schimbări în scădere: estimarea e mai mică decât valoarea, sau lipsește
  int shown = 0; for (int a = 60; a <= 240; a += 20) for (int b = -40; b <= 40; b += 10) for (int c = 4; c <= 24; c += 4) for (int d = 4; d <= 24; d += 4) { int v3 = a, v2 = v3 + c, v1 = v2 + d, v0 = v1 + b; auto p = soon(series(0, 5, {v0 + b, v0, v1 + d, v1, v2, v3})); if (p) { ++shown; CHECK(*p < a); } } CHECK(shown > 100);
}
TEST(predict_uneven_and_one_minute) { CHECK(soon(pts({{0, 150}, {3, 144}, {9, 132}, {11, 128}, {20, 110}})) == 80); std::vector<Reading> m; for (int i = 0; i <= 25; ++i) m.push_back({at(i), 160 - 2 * i, Trend::Unknown}); CHECK(soon(m) == 80); }
