// SPDX-License-Identifier: GPL-3.0-only
#include "core/day_state.h"
#include <algorithm>
#include <cstdio>
#include <format>
std::string save_day(const DayState& d) { return std::format("{} {} {} {} {} {}\n", d.date, d.stars, d.sweet_ms, d.asked, d.total, d.forgot_ms); }
DayState read_day(const std::string& t) { DayState d; long long s = 0, f = 0; int n = sscanf_s(t.c_str(), "%d %u %lld %u %d %lld", &d.date, &d.stars, &s, &d.asked, &d.total, &f); if (n < 3 || d.date < 20200101 || d.stars > 31 || s < 0 || d.asked > 31 || (d.asked & d.stars) || d.total < 0 || d.total > 100'000 || f < 0) return {}; d.sweet_ms = s; d.forgot_ms = f; return d; }
bool good_code(const std::string& s) { return s.size() == 4 && s.find_first_not_of("0123456789") == s.npos; }
bool may_choose_code(bool has, int64_t forgot, int64_t now) { return !has || (forgot > 0 && now - forgot >= 24 * 3'600'000ll); }
CodeGate::R CodeGate::check(const std::string& given, const std::string& real, int64_t now) { if (now < until) return R::Wait; if (good_code(real) && given == real) { wrong = 0; return R::Open; } if (++wrong >= 5) { wrong = 0; until = now + 60'000; return R::Wait; } return R::Wrong; }
int next_medal(int n) { for (int k : {10, 25, 50, 100}) if (n < k) return k; return (n / 100 + 1) * 100; }
void PlayClock::tick(bool on, int64_t now) {
  if (on) { if (seen_ && now - seen_ > 10 * 60'000) { total_ = 0; told_ = 0; } if (playing_ && last_ && now > last_) total_ += std::min<int64_t>(now - last_, 20'000); seen_ = now; } else if (seen_ && now - seen_ > 10 * 60'000) { total_ = 0; told_ = 0; seen_ = 0; } playing_ = on; last_ = now; }  // un salt mare (laptop adormit) nu se numără
int PlayClock::pause_in(int every) const { if (every <= 0) return -1; int64_t e = every * 60'000ll; return int((e - total_ % e + 59'999) / 60'000); }
bool PlayClock::due(int every) { if (every <= 0) return false; int n = int(total_ / (every * 60'000ll)); if (n <= told_) return false; told_ = n; return true; }
