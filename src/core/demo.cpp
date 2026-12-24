// SPDX-License-Identifier: GPL-3.0-only
#include "core/demo.h"
#include <algorithm>
#include <cmath>
// m = minute față de pornire (negativ: trecut)
static int wave(double m) { return int(std::lround(118 + 26 * std::sin(m / 70.0) + 9 * std::sin(m / 23.0))); }
static int value(const std::string& s, double m) {
  auto from = [&](double v, double k) { double x = v + k * m; return int(std::lround(m < -75 ? wave(m) : m < -45 ? wave(m) + (x - wave(m)) * (m + 75) / 30 : x)); };
  if (s == "steady" || s == "versiune") return m > 0 ? int(std::lround(142 - 14 * std::sin(m / 40.0))) : from(142, -0.8);
  if (s == "falling") return std::max(62, from(98, -2.6));
  if (s == "low") return m > 0 ? int(std::lround(std::min(96.0, 66 + std::max(0.0, m - 8) * 1.4))) : from(66, -1.2);
  if (s == "very_low") return m > 0 ? int(std::lround(std::min(98.0, 49 + std::max(0.0, m - 6) * 1.7))) : from(49, -1.6);
  if (s == "high") return m > 0 ? 268 : from(268, 1.8);
  return from(112, -0.2);
}
bool is_demo_name(const std::string& s) { for (auto n : {"steady", "falling", "low", "very_low", "high", "old", "versiune"}) if (s == n) return true; return false; }
FetchResult demo_fetch(const std::string& s, int64_t start, int64_t since, int64_t now) {
  FetchResult r; r.status = FetchStatus::Ok; int64_t base = start - kMinute;
  for (int64_t t = base - 288 * 5 * kMinute; t <= now; t += 5 * kMinute) {
    if (t < since || (s == "old" && t > start - 19 * kMinute)) continue;
    double m = double(t - base) / kMinute; int v = value(s, m); double k = value(s, m) - value(s, m - 5);
    r.readings.push_back({t, v, k > 10 ? Trend::SingleUp : k > 5 ? Trend::FortyFiveUp : k < -10 ? Trend::SingleDown : k < -5 ? Trend::FortyFiveDown : Trend::Flat});
  }
  auto& e = r.extras; e.iob_u = 2.1; e.cob_g = 18; e.basal_uh = 0.85; e.reservoir_u = 86; e.last_dose_u = 4; e.last_dose_ms = start - 92 * kMinute; e.carbs_g = 45; e.carbs_4h = 45; e.carbs_ms = start - 88 * kMinute;
  e.sensor_ms = start - (6 * 1440 + 4 * 60) * kMinute; e.cannula_ms = start - (1440 + 9 * 60) * kMinute; e.insulin_ms = start - (4 * 1440 + 60) * kMinute;
  return r;
}
