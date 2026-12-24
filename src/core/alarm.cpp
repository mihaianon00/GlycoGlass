// SPDX-License-Identifier: GPL-3.0-only
#include "core/alarm.h"
#include "core/trend.h"
#include <algorithm>
using enum AlarmKind;

Freshness freshness(int64_t t, int64_t now) {
  int64_t age = now - t;
  if (age < -2 * kMinute || age >= 15 * kMinute) return Freshness::Stale;  // „din viitor” înseamnă ceas greșit
  return age < 10 * kMinute ? Freshness::Fresh : Freshness::Aging;
}
const AlarmRule* rule_for(const AlarmConfig& c, AlarmKind k) {
  switch (k) { case RisingFast: return &c.rising; case High: return &c.high; case VeryHigh: return &c.very_high; case NoData: return &c.no_data; case FallingFast: return &c.falling; case Low: return &c.low; case VeryLow: return &c.very_low; default: return nullptr; }
}
static int family(AlarmKind k) { return k == None ? 0 : k <= VeryHigh ? 1 : k == NoData ? 2 : 3; }

AlarmKind AlarmEngine::decide(std::span<const Reading> h, int64_t now, bool trusted) const {
  const auto& c = cfg_;
  bool may_no_data = c.no_data.on && now >= no_data_after_;
  int64_t limit = c.no_data.threshold * kMinute;
  if (h.empty()) return may_no_data && now - first_tick_ >= limit ? NoData : None;
  int64_t age = now - h.back().t_ms;
  if (!trusted || freshness(h.back().t_ms, now) == Freshness::Stale) {
    if (may_no_data && (!trusted || age < 0 || age >= limit)) return NoData;
    return family(st_.kind) == 3 ? st_.kind : None;  // o glicemie scăzută nu dispare doar pentru că nu mai vin date
  }
  int v = h.back().mgdl; auto was = st_.kind;
  if (c.very_low.on && (v < c.very_low.threshold || (was == VeryLow && v < c.very_low.threshold + 5))) return VeryLow;
  if (c.low.on && (v < c.low.threshold || ((was == Low || was == VeryLow) && v < c.low.threshold + 5))) return Low;
  if (c.falling.on)
    if (auto s = slope_per_min(h, 15)) {
      bool on = *s <= -c.falling.threshold && (v + 15 * *s < c.low.threshold + 10 || (*s <= -(c.falling.threshold + 1) && v + 30 * *s < c.low.threshold + 10));  // o cădere bruscă se spune mai devreme
      bool stays = was == FallingFast && *s <= -1 && v + 15 * *s < c.low.threshold + 20;
      if (on || stays) return FallingFast;
    }
  if (c.very_high.on && (v > c.very_high.threshold || (was == VeryHigh && v > c.very_high.threshold - 5))) return VeryHigh;
  if (c.high.on && (v > c.high.threshold || ((was == High || was == VeryHigh) && v > c.high.threshold - 5))) return High;
  if (c.rising.on)
    if (auto s = slope_per_min(h, 15)) {
      bool on = *s >= c.rising.threshold && (v + 15 * *s > c.high.threshold || (*s >= c.rising.threshold + 2 && v + 30 * *s > c.high.threshold));
      if (on || (was == RisingFast && *s >= 1.5 && v + 15 * *s > c.high.threshold - 20)) return RisingFast;
    }
  return None;
}
int AlarmEngine::level(std::span<const Reading> h, AlarmKind k, int64_t el) const {
  auto s = k == FallingFast || k == RisingFast ? slope_per_min(h, 15) : std::nullopt; const double soon = s && !h.empty() ? h.back().mgdl + 15 * *s : 0;
  switch (k) {  // crește dacă nu răspunde nimeni
    case VeryLow: return 3;
    case Low: return el >= 5 * kMinute ? 3 : 2;
    case FallingFast: return (s && soon < cfg_.low.threshold) || el >= 3 * kMinute ? 2 : 1;
    case VeryHigh: return el >= 15 * kMinute ? 3 : 2;
    case High: case NoData: return el >= 10 * kMinute ? 2 : 1;
    case RisingFast: return s && soon > cfg_.very_high.threshold ? 2 : 1;
    default: return 0;
  }
}
AlarmConfig heard_with(AlarmConfig c, bool phone) { if (c.phone_rings && phone) for (auto* r : {&c.low, &c.high, &c.very_high, &c.falling, &c.rising}) r->sound = false; return c; }
AlarmLook look_of(const AlarmState& a, const AlarmConfig& c) {
  AlarmLook r; if (a.kind == None || a.snoozed) return r; auto* rule = rule_for(c, a.kind); const bool loud = rule && rule->sound;
  if (c.force <= 0) { r.edge = a.stage >= 2 ? 2 : 0; r.sound = loud && a.stage >= 3 ? 2 : 0; return r; }
  const int n = c.force >= 2 ? std::min(3, a.level + 1) : a.level; r.full = n >= 3 && a.kind != NoData; r.edge = n; r.sound = !loud ? 0 : n >= 2 ? 2 : 1; return r;
}
AlarmState AlarmEngine::tick(std::span<const Reading> h, int64_t now, bool trusted) {
  if (first_tick_ < 0) first_tick_ = now;
  auto k = decide(h, now, trusted);
  if (k != st_.kind) {
    bool same = (family(k) == family(st_.kind) || (k == NoData && family(st_.kind) == 3)) && !st_.snoozed;  // dacă se înrăutățește sau pică senzorul în timpul unei glicemii mici, sunetul nu o ia de la capăt
    st_.kind = k; if (!same) st_.since_ms = now;
  }
  int64_t el = now - st_.since_ms;
  st_.stage = k == None ? 0 : k == VeryLow || el >= 2 * kMinute ? 3 : el >= kMinute ? 2 : 1;
  st_.level = level(h, k, el);
  st_.snoozed = k != None && now < snooze_until_ && family(k) == family(snooze_kind_) && k <= snooze_kind_;
  return st_;
}
void AlarmEngine::snooze(int64_t now, int minutes) {
  auto* r = rule_for(cfg_, st_.kind); if (!r) return;
  int m = std::max(1, minutes ? minutes : r->snooze_min);
  if (st_.kind == VeryLow) m = std::min(m, 15);
  snooze_until_ = now + m * kMinute; snooze_kind_ = st_.kind; st_.snoozed = true;
}
void AlarmEngine::clock_moved(int64_t d) { st_.since_ms += d; if (first_tick_ >= 0) first_tick_ += d; if (no_data_after_) no_data_after_ += d; if (snooze_until_) snooze_until_ += d; }
void AlarmEngine::hold_no_data(int64_t until) { no_data_after_ = until; st_ = {}; }
