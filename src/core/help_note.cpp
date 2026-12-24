// SPDX-License-Identifier: GPL-3.0-only
#include "core/help_note.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include <windows.h>
#include <algorithm>
#include <format>
static std::string hour(int64_t ms) { uint64_t t = uint64_t(ms + 11'644'473'600'000) * 10'000; FILETIME f{DWORD(t), DWORD(t >> 32)}; SYSTEMTIME u{}, l{}; FileTimeToSystemTime(&f, &u); SystemTimeToTzSpecificLocalTime(nullptr, &u, &l); return std::format("{}:{:02}", l.wHour, l.wMinute); }
static std::string day(int64_t ms) { uint64_t t = uint64_t(ms + 11'644'473'600'000) * 10'000; FILETIME f{DWORD(t), DWORD(t >> 32)}; SYSTEMTIME u{}, l{}; FileTimeToSystemTime(&f, &u); SystemTimeToTzSpecificLocalTime(nullptr, &u, &l); return std::format("{:02}.{:02}.{}", l.wDay, l.wMonth, l.wYear); }
std::string help_contact(const Settings& s) { return !s.help.contact.empty() ? s.help.contact : s.kids.adult; } std::string help_phone(const Settings& s) { return !s.help.phone.empty() ? s.help.phone : s.kids.phone; }
std::string help_place(const Settings& s) { if (!s.help.place.empty()) return s.help.place; SYSTEM_POWER_STATUS p{}; bool laptop = GetSystemPowerStatus(&p) && p.BatteryFlag != 128 && p.BatteryFlag != 255; return narrow(laptop ? ro::kLaptopPlace : ro::kDesktopPlace); }
bool help_ready(const Settings& s) { auto& h = s.help; return h.agreed && ((h.by == HelpBy::Ntfy && h.topic.size() >= 16 && !h.server.empty()) || (h.by == HelpBy::Telegram && !h.chat.empty()) || (h.by == HelpBy::Address && !h.hook.empty())); }
std::string phone_digits(const std::string& p) { std::string d; bool plus = false; for (char c : p) { if (c == '+' && d.empty()) plus = true; if (c >= '0' && c <= '9') d += c; } if (plus) return d; if (d.starts_with("00")) return d.substr(2); if (d.size() == 10 && (d.starts_with("07") || d.starts_with("02") || d.starts_with("03"))) return "4" + d; return d.size() <= 4 ? d : std::string(); }  // alt format decât cel românesc: cerem prefixul țării, nu ghicim
HelpText help_text(const Snapshot& s, const Settings& set, HelpWhy why, int64_t now) {
  auto who = set.help.person.empty() ? narrow(ro::kSomeone) : set.help.person; auto n = [](double v) { return narrow(number_ro(v, 1)); }; HelpText r; bool help = why == HelpWhy::Button || why == HelpWhy::NoAnswer; r.title = why == HelpWhy::Test ? narrow(ro::kHelpTestTitle) : why == HelpWhy::Clear ? who + narrow(ro::kHelpClearTitle) : who + narrow(ro::kHelpTitle); std::string b;
  if (why == HelpWhy::NoAnswer) b += narrow(std::vformat(ro::kHelpNoAnswer, std::make_wformat_args(set.help.wait_min))) + "\n"; if (why == HelpWhy::Button) b += narrow(ro::kHelpPressed) + "\n"; if (why == HelpWhy::Test) b += narrow(ro::kHelpTestBody) + "\n";
  if (set.help.values) {
    auto unknown = narrow(ro::kUnknownWord); std::string g = unknown; if (!s.last24h.empty()) { auto& q = s.last24h.back(); const bool old = freshness_of(s, now) == Freshness::Stale; static const wchar_t* kGo[] = {L" ↑↑", L" ↑", L" ↗", L" →", L" ↘", L" ↓", L" ↓↓"}; int t = int(q.trend); g = (set.mmol ? n(q.mgdl / 18.0156) : std::to_string(q.mgdl)) + " " + narrow(unit_text(set.mmol)) + (t >= 0 && t < 7 && !old ? narrow(kGo[t]) : "") + narrow(ro::kAtHour) + hour(q.t_ms) + (old ? narrow(ro::kOldValue) : ""); }
    b += narrow(ro::kGlucoseLine) + g + "\n" + narrow(ro::kIobLine) + (s.extras.iob_u ? n(*s.extras.iob_u) + " U" : unknown) + "\n"; b += narrow(ro::kCarbLine); if (s.extras.carbs_g && s.extras.carbs_ms && now - *s.extras.carbs_ms < 24 * 3'600'000ll) { b += n(*s.extras.carbs_g) + " g" + narrow(ro::kAtHour) + hour(*s.extras.carbs_ms); if (s.extras.carbs_4h && *s.extras.carbs_4h > *s.extras.carbs_g + .5) b += " (" + n(*s.extras.carbs_4h) + " g" + narrow(ro::kInFourHours) + ")"; } else b += narrow(ro::kNothingNoted); b += "\n"; }
  b += narrow(ro::kFromLine) + help_place(set) + (help && !set.help.address.empty() ? ", " + set.help.address : "") + "\n" + narrow(ro::kSentLine) + day(now) + ", " + hour(now); r.body = std::move(b); return r;
}
HelpSight help_sight(const Snapshot& s, int64_t now) {
  HelpSight q{s.alarm}; if (s.last24h.empty()) return q; auto& r = s.last24h.back(); q.fresh = freshness_of(s, now); q.measured_ms = r.t_ms; if (q.fresh != Freshness::Stale) q.mgdl = r.mgdl; return q;
}
void HelpWatch::answer(bool arrived, int64_t t) {
  auto was = flying_; flying_ = Act::None; if (was == Act::None) return;
  if (!arrived) { ++fails_; again_ = t + std::min(fails_, 5) * 60'000ll; return; }
  fails_ = 0; again_ = 0; if (was == Act::Clear) { owed_ = false; return; } ++times_; last_ = t; owed_ = true;
}
HelpWatch::Act HelpWatch::step(const HelpSight& q, const Settings& s, int64_t t) {
  if (!s.help.automatic || !help_ready(s)) { *this = {}; return Act::None; }
  if (seen_ && t - seen_ > 3 * 60'000) { since_ = 0; if (t - seen_ > 30 * 60'000) { times_ = fails_ = 0; again_ = 0; } } seen_ = t;  // laptopul a dormit: numărăm de la capăt; după mult timp e alt episod
  if (flying_ != Act::None && t - asked_ > 2 * 60'000) answer(false, t);  // nu a mai venit niciun răspuns
  using enum AlarmKind; const auto k = q.alarm.kind; const bool low = k == Low || k == VeryLow, off = k == None || k == High || k == VeryHigh;
  const int back = std::max(70, (s.alarms.low.on ? s.alarms.low.threshold : s.alarms.very_low.threshold) + 5); const bool well = off && q.mgdl && q.fresh == Freshness::Fresh && *q.mgdl >= back;
  if (well) { if (!well_from_) well_from_ = q.measured_ms; else if (q.measured_ms - well_from_ >= 4 * 60'000) { over_ = true; since_ = 0; times_ = 0; if (!s.help.clear) owed_ = false; } }
  else if (!off || (q.mgdl && *q.mgdl < back)) { well_from_ = 0; over_ = false; }
  auto ask = [&](Act a) { flying_ = a; asked_ = t; return a; }; const bool may = flying_ == Act::None && t >= again_;
  if (well && over_ && owed_) return may ? ask(Act::Clear) : Act::None;
  bool unanswered = low && q.alarm.stage > 0 && !q.alarm.snoozed; if (since_ && !low && !q.mgdl && !q.alarm.snoozed) unanswered = true;  // era mică și fără răspuns, apoi a tăcut senzorul: numărătoarea merge mai departe
  if (!unanswered) { since_ = 0; return Act::None; } if (!since_) since_ = t;
  if (!may || t - since_ < s.help.wait_min * 60'000ll || times_ >= 3 || (times_ && t - last_ < 15 * 60'000)) return Act::None; return ask(Act::Send);
}
