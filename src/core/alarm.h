// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/reading.h"
#include <span>

enum class AlarmKind { None, RisingFast, High, VeryHigh, NoData, FallingFast, Low, VeryLow };  // în ordinea urgenței
enum class Freshness { Fresh, Aging, Stale };                                       // <10, 10-15, >=15 min
struct AlarmRule { bool on; int threshold; bool sound; int snooze_min; bool operator==(const AlarmRule&) const = default; };
struct AlarmConfig {
  float volume = 0.7f; int force = 1; bool phone_rings = false;  // cât de tare te anunț: 0 blând, 1 în trepte, 2 insistent
  AlarmRule very_low{true, 54, true, 15}, low{true, 70, true, 15}, high{true, 250, true, 60}, very_high{true, 300, true, 60},
      no_data{true, 15, true, 30}, falling{true, 2, true, 15}, rising{true, 3, true, 30};  // no_data: minute; falling și rising: mg/dL pe minut
  bool operator==(const AlarmConfig&) const = default;
};
struct AlarmState { AlarmKind kind = AlarmKind::None; int stage = 0; int64_t since_ms = 0; bool snoozed = false; int level = 0; };  // stage: de cât timp stă fără răspuns, 1..3; level: cât e de gravă, 1 atenție, 2 importantă, 3 gravă

// Ce se vede și ce se aude, după cât e de gravă și cum a ales omul. full: pe tot ecranul, până răspunde.
struct AlarmLook { bool full = false; int edge = 0; int sound = 0; bool operator==(const AlarmLook&) const = default; };  // edge: 1 subțire, 2 lată, 3 lată și puternică; sound: 1 o dată la 5 minute, 2 se repetă
AlarmLook look_of(const AlarmState&, const AlarmConfig&);
AlarmConfig heard_with(AlarmConfig, bool from_phone);  // phone_rings: cât glicemia vine direct de la telefon, el sună, iar laptopul numai arată. Sub pragul „Foarte scăzută” și la „Fără date” sună și laptopul; din Nightscout sună mereu
Freshness freshness(int64_t reading_ms, int64_t now_ms);
const AlarmRule* rule_for(const AlarmConfig&, AlarmKind);

class AlarmEngine {
 public:
  explicit AlarmEngine(AlarmConfig c) : cfg_(c) {}
  AlarmState tick(std::span<const Reading> h, int64_t now_ms, bool trusted = true);  // trusted = false: nu știm cât de vechi sunt valorile
  void snooze(int64_t now_ms, int minutes = 0);  // 0 = cât scrie în reguli; foarte scăzută: cel mult 15
  void set_config(AlarmConfig c) { cfg_ = c; }
  void clock_moved(int64_t by_ms);  // ceasul a fost potrivit: amânările și sunetul își păstrează durata adevărată
  void hold_no_data(int64_t until_ms);  // după pornire sau trezire: întâi încearcă să citească

 private:
  AlarmKind decide(std::span<const Reading> h, int64_t now_ms, bool trusted) const;
  int level(std::span<const Reading> h, AlarmKind, int64_t unanswered_ms) const;
  AlarmConfig cfg_;
  AlarmState st_;
  int64_t first_tick_ = -1, no_data_after_ = 0, snooze_until_ = 0;
  AlarmKind snooze_kind_ = AlarmKind::None;
};
