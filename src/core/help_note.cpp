// SPDX-License-Identifier: GPL-3.0-only
#include "core/help_note.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include <windows.h>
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
    auto unknown = narrow(ro::kUnknownWord); std::string g = unknown; if (!s.last24h.empty()) { auto& q = s.last24h.back(); int64_t old = std::max<int64_t>(0, now - q.t_ms); static const wchar_t* kGo[] = {L" ↑↑", L" ↑", L" ↗", L" →", L" ↘", L" ↓", L" ↓↓"}; int t = int(q.trend); g = (set.mmol ? n(q.mgdl / 18.0156) : std::to_string(q.mgdl)) + " " + narrow(unit_text(set.mmol)) + (t >= 0 && t < 7 && old < 15 * 60'000 ? narrow(kGo[t]) : "") + narrow(ro::kAtHour) + hour(q.t_ms) + (old >= 15 * 60'000 ? narrow(ro::kOldValue) : ""); }
    b += narrow(ro::kGlucoseLine) + g + "\n" + narrow(ro::kIobLine) + (s.extras.iob_u ? n(*s.extras.iob_u) + " U" : unknown) + "\n"; b += narrow(ro::kCarbLine); if (s.extras.carbs_g && s.extras.carbs_ms && now - *s.extras.carbs_ms < 24 * 3'600'000ll) { b += n(*s.extras.carbs_g) + " g" + narrow(ro::kAtHour) + hour(*s.extras.carbs_ms); if (s.extras.carbs_4h && *s.extras.carbs_4h > *s.extras.carbs_g + .5) b += " (" + n(*s.extras.carbs_4h) + " g" + narrow(ro::kInFourHours) + ")"; } else b += narrow(ro::kNothingNoted); b += "\n"; }
  b += narrow(ro::kFromLine) + help_place(set) + (help && !set.help.address.empty() ? ", " + set.help.address : "") + "\n" + narrow(ro::kSentLine) + day(now) + ", " + hour(now); r.body = std::move(b); return r;
}
HelpWatch::Act HelpWatch::step(const AlarmState& a, std::optional<int> v, const Settings& s, int64_t now) {
  bool low = (a.kind == AlarmKind::VeryLow || a.kind == AlarmKind::Low) && a.stage > 0, unanswered = low && !a.snoozed; if (!s.help.automatic || !help_ready(s)) { since_ = last_ = 0; times_ = 0; return Act::None; }
  if (times_ && v && *v >= s.target_lo) { since_ = last_ = 0; times_ = 0; return s.help.clear ? Act::Clear : Act::None; } if (now - seen_ > 3 * 60'000 || now < seen_) since_ = 0; seen_ = now;  // laptopul a dormit: o luăm de la capăt
  if (since_ && !low && !v && !a.snoozed) unanswered = true;  // era mică și fără răspuns, apoi a tăcut senzorul: numărătoarea merge mai departe
  if (!unanswered) { since_ = 0; return Act::None; } if (!since_) since_ = now; if (now - since_ < s.help.wait_min * 60'000ll) return Act::None; if (times_ >= 3 || (times_ && now - last_ < 15 * 60'000)) return Act::None; ++times_; last_ = now; return Act::Send;
}
