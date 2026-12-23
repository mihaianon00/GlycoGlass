// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "core/language.h"
#include "core/reading.h"
TEST(parse_sorts_and_dedups) {
  auto r = parse_sgv(R"([{"date":600000,"sgv":142,"direction":"Flat"},{"date":300000,"sgv":146,"direction":"FortyFiveDown"},{"date":600000,"sgv":142,"direction":"Flat"}])");
  CHECK(r.size() == 2); if (r.size() != 2) return;
  CHECK(r[0].mgdl == 146); CHECK(r[1].trend == Trend::Flat);
}
TEST(parse_drops_sensor_error_codes) { CHECK(parse_sgv(R"([{"date":1,"sgv":5},{"date":2,"sgv":12}])").empty()); }
TEST(parse_keeps_very_low_values) { CHECK(parse_sgv(R"([{"date":1,"sgv":13}])").size() == 1); CHECK(parse_sgv(R"([{"date":1,"sgv":38}])").size() == 1); }
TEST(parse_drops_impossible) { CHECK(parse_sgv(R"([{"date":1,"sgv":601},{"date":2},{"sgv":100},{"date":3,"sgv":"x"}])").empty()); }
TEST(parse_bad_entry_keeps_good_ones) { CHECK(parse_sgv(R"([7,null,{"date":3,"sgv":"x"},{"date":4,"sgv":100}])").size() == 1); }
TEST(parse_bad_json_is_empty) { CHECK(parse_sgv("<html>").empty()); CHECK(parse_sgv("").empty()); CHECK(parse_sgv("{}").empty()); }
TEST(unknown_direction) { auto r = parse_sgv(R"([{"date":1,"sgv":100,"direction":"NOT COMPUTABLE"}])"); CHECK(r.size() == 1 && r[0].trend == Trend::Unknown); }
TEST(format_units) { if (speak_english()) return; CHECK(format_value(142, false) == L"142"); CHECK(format_value(142, true) == L"7,9"); CHECK(format_value(180, true) == L"10,0"); }
