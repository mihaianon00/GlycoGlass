// SPDX-License-Identifier: GPL-3.0-only
#include "core/day_state.h"
#include <algorithm>
#include <cstdio>
#include <format>
std::string save_day(const DayState& d) { return std::format("{} {} {}\n", d.date, d.stars, d.sweet_ms); }
DayState read_day(const std::string& t) { DayState d; long long s = 0; if (sscanf_s(t.c_str(), "%d %u %lld", &d.date, &d.stars, &s) != 3 || d.date < 20200101 || d.stars > 31 || s < 0) return {}; d.sweet_ms = s; return d; }
void PlayClock::tick(bool on, int64_t now) {
  if (on) { if (seen_ && now - seen_ > 10 * 60'000) { total_ = 0; told_ = 0; } if (playing_ && last_ && now > last_) total_ += std::min<int64_t>(now - last_, 20'000); seen_ = now; } else if (seen_ && now - seen_ > 10 * 60'000) { total_ = 0; told_ = 0; seen_ = 0; } playing_ = on; last_ = now; }  // un salt mare (laptop adormit) nu se numără
int PlayClock::pause_in(int every) const { if (every <= 0) return -1; int64_t e = every * 60'000ll; return int((e - total_ % e + 59'999) / 60'000); }
bool PlayClock::due(int every) { if (every <= 0) return false; int n = int(total_ / (every * 60'000ll)); if (n <= told_) return false; told_ = n; return true; }
