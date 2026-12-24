// SPDX-License-Identifier: GPL-3.0-only
#include "guard/alarm_text.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include <algorithm>
using enum AlarmKind;
static const wchar_t* title_of(AlarmKind k) {
  switch (k) { case High: return ro::kHigh; case VeryHigh: return ro::kVeryHigh; case NoData: return ro::kNoData; case FallingFast: return ro::kFalling; case Low: return ro::kLow; case VeryLow: return ro::kVeryLow; default: return L""; }
}
static const wchar_t* why(FetchStatus s) { return s == FetchStatus::Offline ? ro::kOffline : s == FetchStatus::Denied || s == FetchStatus::SecretRejected ? ro::kDenied : s == FetchStatus::BadResponse ? ro::kBad : ro::kOld; }

CardText card_text(const Snapshot& s, const Settings& set, SoundResult snd, int64_t now) {
  CardText c; auto k = s.alarm.kind; bool hidden = std::any_of(set.widgets.begin(), set.widgets.end(), [](auto& w) { return w.discreet; });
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
    c.detail = std::wstring(s.clock == ClockState::Doubt ? ro::kClockDoubt : why(s.source)) + L" ";
    if (!r) c.detail += ro::kNever; else c.detail += hidden ? fill(ro::kReadAgo, age) : ro::kLastValue + c.value + L", " + fill(ro::kAgo, age);
    c.value.clear();
  } else if (r) {
    if (s.delta && !hidden) c.detail = delta_text(*s.delta, set.mmol) + L" " + unit_text(set.mmol) + L", ";
    c.detail += fill(ro::kReadAgo, age); if (s.fresh != Freshness::Fresh) c.detail += ro::kOldData;
  }
  if (k == FallingFast) { c.note = ro::kFallTip; if (s.predict && !hidden) c.detail += std::wstring(L". ") + ro::kIn15 + format_value(*s.predict, set.mmol); }
  if (rule && rule->sound && snd != SoundResult::Playing) c.detail += std::wstring(L"\n") + ro::kNoSound;
  if (k == High || k == VeryHigh) c.note = ro::kHighTip;
  if (low) {
    c.note = k == VeryLow || (s.low && s.low->urgent) ? ro::kUrgent : ro::kNotUrgent;
    auto step = s.low ? s.low->step : LowStep::TakeCarbs; c.active_step = step == LowStep::TakeCarbs ? 1 : step == LowStep::Waiting ? 2 : 3;
    c.buttons.push_back({ro::kTook, Command::TookCarbs, true});
  }
  int m = rule ? rule->snooze_min : 15; if (k == VeryLow) m = std::min(m, 15);
  c.buttons.push_back({(low ? ro::kSnooze : ro::kSeen) + std::to_wstring(m) + ro::kMin, Command::Snooze, !low});
  return c;
}
