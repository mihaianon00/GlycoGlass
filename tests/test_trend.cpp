// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "core/trend.h"
TEST(delta_five_min_sensor) { CHECK(delta5(series(0, 5, {150, 146, 142})) == -4); }
TEST(delta_one_min_sensor) { CHECK(delta5(series(0, 1, {150, 149, 148, 147, 146, 145})) == -5); }
TEST(delta_none_after_gap) { CHECK(!delta5(series(0, 20, {150, 142}))); CHECK(!delta5({})); }
TEST(slope_simple) { auto s = slope_per_min(series(0, 5, {120, 110, 100}), 15); CHECK(s && approx(*s, -2.0)); }
TEST(predict_line) { CHECK(predict15(series(0, 5, {150, 145, 140, 135})) == 120); }
TEST(predict_needs_three) { CHECK(!predict15(series(0, 5, {150, 145}))); }
TEST(predict_stops_at_gap) { auto a = series(0, 5, {300, 300, 300}); append(a, series(40 * 60000, 5, {100, 100, 100})); CHECK(predict15(a) == 100); }
TEST(predict_is_limited) { CHECK(predict15(series(0, 5, {120, 80, 40})) == 20); CHECK(predict15(series(0, 5, {300, 400, 500})) == 500); }
TEST(stats_bounds_inclusive) {
  auto s = day_stats(series(0, 5, {69, 70, 180, 181}), 70, 180); CHECK(s.has_value()); if (!s) return;
  CHECK(s->in_range_pct == 50); CHECK(s->below_pct == 25); CHECK(s->above_pct == 25); CHECK(s->mean == 125);
}
TEST(stats_empty) { CHECK(!day_stats({}, 70, 180)); }
TEST(predict_follows_a_new_fall) {  // urcase, apoi scade cu 13 la 5 minute: estimarea nu are voie să liniștească
  auto h = series(0, 5, {100, 110, 122, 133, 142, 149, 150, 137, 124, 111, 98}); auto p = predict15(h); CHECK(p && *p <= 65 && *p >= 50);
}
