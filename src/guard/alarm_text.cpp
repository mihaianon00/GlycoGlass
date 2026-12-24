// SPDX-License-Identifier: GPL-3.0-only
#include "guard/alarm_text.h"
#include "core/format_ro.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include <algorithm>
using enum AlarmKind;
static const wchar_t* title_of(AlarmKind k) {
  switch (k) { case RisingFast: return ro::kRiseFast; case High: return ro::kHigh; case VeryHigh: return ro::kVeryHigh; case NoData: return ro::kNoData; case FallingFast: return ro::kFalling; case Low: return ro::kLow; case VeryLow: return ro::kVeryLow; default: return L""; }
}
static const wchar_t* why(FetchStatus s) { return s == FetchStatus::Offline ? ro::kOffline : s == FetchStatus::Denied || s == FetchStatus::SecretRejected ? ro::kDenied : s == FetchStatus::BadResponse ? ro::kBad : ro::kOld; }

CarbWords carb_words(const Settings& s) { const int g = s.low_carbs; if (g < 3) return {ro::kTake, theme_of(s).id == "copii" ? ro::kTakeKid : ro::kTakeHow, ro::kTook}; auto n = std::to_wstring(g); return {fill(ro::kTakeG, n), fill(ro::kTakeMl, std::to_wstring((g * 8 + 5) / 10 * 10)), fill(ro::kTookG, n)}; }
CardText card_text(const Snapshot& s, const Settings& set, SoundResult snd, int64_t now) {
  CardText c; auto k = s.alarm.kind; c.level = s.alarm.level; bool hidden = std::any_of(set.widgets.begin(), set.widgets.end(), [](auto& w) { return w.discreet; });
  bool low = k == Low || k == VeryLow, loud = k != None && !s.alarm.snoozed;
  const Reading* r = s.last24h.empty() ? nullptr : &s.last24h.back();
  c.value = hidden ? ro::kHidden : r ? format_value(r->mgdl, set.mmol) : L"—"; c.red = low;
  if (!loud || (low && s.low && s.low->step == LowStep::Done)) {
    if (!s.low || s.low->step == LowStep::TakeCarbs) return {};
    c.kind = CardText::Pill;
    if (s.low->step == LowStep::Waiting) { c.title = ro::kRecheckIn + std::to_wstring((s.low->seconds_left + 59) / 60) + ro::kMin; if (s.low->urgent) c.detail = ro::kUrgent; c.red = s.low->urgent; }
    else if (s.low->step == LowStep::Recheck) c.title = ro::kWaitingValue;
    else { c.title = hidden ? std::wstring(ro::kBackDiscreet) : ro::kBack + c.value; c.red = false; }
    return c;
  }
  c.kind = low ? CardText::LowCard : CardText::Card;
  auto* rule = rule_for(set.alarms, k);
  c.title = title_of(k);
  auto age = r ? minutes_text(now - r->t_ms) : L"";
  if (k == NoData) {
    c.detail = std::wstring(s.clock == ClockState::Doubt ? ro::kClockDoubt : s.from == From::Phone && s.source == FetchStatus::Offline ? ro::kPhoneOffline : s.from == From::Phone && s.source == FetchStatus::Denied ? ro::kPhoneDenied : why(s.source)) + L" ";
    if (!r) c.detail += ro::kNever; else c.detail += hidden ? fill(ro::kReadAgo, age) : ro::kLastValue + c.value + L", " + fill(ro::kAgo, age);
    c.value.clear();
  } else if (r) {
    if (s.delta && !hidden) c.detail = delta_text(*s.delta, set.mmol) + L" " + unit_text(set.mmol) + L", ";
    c.detail += fill(ro::kReadAgo, age); if (s.fresh != Freshness::Fresh) c.detail += ro::kOldData;
  }
  if (k == FallingFast) { c.note = ro::kFallTip; if (s.predict && !hidden) c.detail += std::wstring(L". ") + ro::kIn15 + format_value(*s.predict, set.mmol); }
  if (rule && rule->sound && snd != SoundResult::Playing) c.detail += std::wstring(L"\n") + ro::kNoSound;
  if (k == High || k == VeryHigh || k == RisingFast) c.note = k == VeryHigh && set.therapy != Therapy::None ? ro::kVeryHighTip : ro::kHighTip; if (k == RisingFast && s.predict && !hidden) c.detail += std::wstring(L". ") + ro::kIn15 + format_value(*s.predict, set.mmol);
  if (low) {
    c.note = k == VeryLow || (s.low && s.low->urgent) ? ro::kUrgent : ro::kNotUrgent;
    auto step = s.low ? s.low->step : LowStep::TakeCarbs; c.active_step = step == LowStep::TakeCarbs ? 1 : step == LowStep::Waiting ? 2 : 3;
    c.buttons.push_back({carb_words(set).took, Command::TookCarbs, true});
  }
  int m = rule ? rule->snooze_min : 15; if (k == VeryLow) m = std::min(m, 15);
  c.buttons.push_back({(low ? ro::kSnooze : ro::kSeen) + std::to_wstring(m) + ro::kMin, Command::Snooze, !low});
  return c;
}
