// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "core/low_help.h"
TEST(low_starts_with_carbs) { LowHelp l; l.start(0); auto v = l.view(65, true, 0); CHECK(v.step == LowStep::TakeCarbs && v.round == 1 && !v.urgent); }
TEST(low_counts_down) { LowHelp l; l.start(0); l.took_carbs(0); auto v = l.view(65, true, at(5)); CHECK(v.step == LowStep::Waiting); CHECK(v.seconds_left == 600); }
TEST(low_repeats) { LowHelp l; l.start(0); l.took_carbs(0); auto v = l.view(65, true, at(15)); CHECK(v.step == LowStep::TakeCarbs); CHECK(v.round == 2); CHECK(l.view(65, true, at(16)).round == 2); }
TEST(low_done) { LowHelp l; l.start(0); l.took_carbs(0); CHECK(l.view(74, true, at(15)).step == LowStep::Done); }
TEST(low_never_done_without_data) { LowHelp l; l.start(0); l.took_carbs(0); CHECK(l.view(74, false, at(15)).step == LowStep::Recheck); CHECK(l.view(0, false, at(20)).step == LowStep::Recheck); }
TEST(low_urgent_in_every_step) {
  LowHelp l; l.start(0); CHECK(l.view(53, true, 0).urgent); l.took_carbs(0); CHECK(l.view(53, true, at(5)).urgent); CHECK(l.view(53, false, at(15)).urgent); CHECK(l.view(53, true, at(15)).urgent); CHECK(!l.view(54, true, at(16)).urgent);
}
