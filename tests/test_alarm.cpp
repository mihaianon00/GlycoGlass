// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "core/alarm.h"
using enum AlarmKind;
struct E : AlarmEngine { E() : AlarmEngine(AlarmConfig{}) {} };
static AlarmKind kind(int v) { E e; return e.tick(one(v, 0), at(0)).kind; }
static AlarmKind kind(const std::vector<Reading>& h) { E e; return e.tick(h, h.back().t_ms).kind; }
TEST(thresholds) {
  CHECK(kind(53) == VeryLow); CHECK(kind(54) == Low); CHECK(kind(69) == Low); CHECK(kind(70) == None);
  CHECK(kind(250) == None); CHECK(kind(251) == High); CHECK(kind(300) == High); CHECK(kind(301) == VeryHigh);
}
TEST(stages_escalate) { E e; CHECK(e.tick(one(65, 0), at(0)).stage == 1); CHECK(e.tick(one(65, 0), at(1)).stage == 2); CHECK(e.tick(one(65, 0), at(2)).stage == 3); }
TEST(very_low_is_loud_now) { E e; CHECK(e.tick(one(50, 0), at(0)).stage == 3); }
TEST(hysteresis) { E e; e.tick(one(68, 0), at(0)); CHECK(e.tick(one(72, 5), at(5)).kind == Low); CHECK(e.tick(one(75, 10), at(10)).kind == None); }
TEST(hysteresis_high) { E e; e.tick(one(255, 0), at(0)); CHECK(e.tick(one(247, 5), at(5)).kind == High); CHECK(e.tick(one(245, 10), at(10)).kind == None); }
TEST(snooze_then_returns) { E e; e.tick(one(65, 0), at(0)); e.snooze(at(0)); CHECK(e.tick(one(65, 10), at(14)).snoozed); CHECK(!e.tick(one(65, 15), at(16)).snoozed); }
TEST(worse_breaks_snooze) { E e; e.tick(one(65, 0), at(0)); e.snooze(at(0)); auto s = e.tick(one(50, 5), at(5)); CHECK(s.kind == VeryLow && !s.snoozed); }
TEST(snoozed_high_does_not_mute_no_data_or_low) {
  E e; e.tick(one(260, 0), at(0)); e.snooze(at(0)); CHECK(!e.tick(one(65, 5), at(5)).snoozed);
  E f; f.tick(one(260, 0), at(0)); f.snooze(at(0)); auto s = f.tick(one(260, 0), at(16)); CHECK(s.kind == NoData && !s.snoozed);
}
TEST(snoozed_low_does_not_mute_later_high) { E e; e.tick(one(65, 0), at(0)); e.snooze(at(0)); auto s = e.tick(one(260, 10), at(10)); CHECK(s.kind == High && !s.snoozed); }
TEST(very_low_snooze_cap) { AlarmConfig c; c.very_low.snooze_min = 60; AlarmEngine e(c); e.tick(one(50, 0), at(0)); e.snooze(at(0)); CHECK(!e.tick(one(50, 15), at(16)).snoozed); }
TEST(old_value_is_no_data) { E e; CHECK(e.tick(one(110, 0), at(15)).kind == NoData); }
TEST(old_low_stays_low_until_stale) { E e; CHECK(e.tick(one(60, 0), at(12)).kind == Low); }
TEST(low_does_not_vanish_when_no_data_is_off) { AlarmConfig c; c.no_data.on = false; AlarmEngine e(c); e.tick(one(60, 0), at(0)); CHECK(e.tick(one(60, 0), at(20)).kind == Low); }
TEST(future_value_not_fresh) { CHECK(freshness(at(10), at(0)) == Freshness::Stale); CHECK(freshness(at(1), at(0)) == Freshness::Fresh); CHECK(freshness(at(0), at(10)) == Freshness::Aging); }
TEST(future_value_gives_no_data) { E e; CHECK(e.tick(one(110, 30), at(0)).kind == NoData); }
TEST(falling_only_when_near) { CHECK(kind(series(0, 5, {120, 110, 100})) == FallingFast); CHECK(kind(series(0, 5, {270, 260, 250})) == None); }
TEST(getting_worse_does_not_go_quiet) {
  E e; auto h = series(0, 5, {120, 110, 100}); e.tick(h, at(10)); CHECK(e.tick(h, at(12)).stage == 3);
  append(h, series(int64_t(at(15)), 5, {65})); auto s = e.tick(h, at(15)); CHECK(s.kind == Low && s.stage == 3);
}
TEST(no_reading_ever) { E e; CHECK(e.tick({}, at(0)).kind == None); CHECK(e.tick({}, at(15)).kind == NoData); }
TEST(turned_off_rule_is_silent) { AlarmConfig c; c.high.on = c.very_high.on = false; AlarmEngine e(c); CHECK(e.tick(one(320, 0), at(0)).kind == None); }
TEST(very_low_off_still_low) { AlarmConfig c; c.very_low.on = false; AlarmEngine e(c); CHECK(e.tick(one(45, 0), at(0)).kind == Low); }
TEST(very_low_then_no_data_does_not_go_quiet) {  // senzorul pică în timpul unei glicemii foarte scăzute
  AlarmEngine e{AlarmConfig{}}; const int64_t t = 1'800'000'000'000; std::vector<Reading> h{{t, 49, Trend::Flat}}; AlarmState s;
  for (int m = 0; m <= 15; ++m) s = e.tick(h, t + m * kMinute);
  CHECK(s.kind == AlarmKind::NoData); CHECK(s.stage == 3);
}
