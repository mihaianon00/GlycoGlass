// SPDX-License-Identifier: GPL-3.0-only
#include "core/low_help.h"
static constexpr int64_t kWait = 15 * 60'000;
void LowHelp::start(int64_t) { waiting_ = false; round_ = 1; }
void LowHelp::took_carbs(int64_t now) { waiting_ = true; until_ = now + kWait; }
LowView LowHelp::view(int mgdl, int64_t measured, bool fresh, bool alarm_low, int64_t now) {
  LowView v; v.urgent = mgdl > 0 && mgdl < 54;
  if (waiting_) {
    if (now < until_) { v.step = LowStep::Waiting; v.seconds_left = int((until_ - now + 999) / 1000); }
    else if (!fresh || mgdl <= 0) v.step = LowStep::Recheck;  // fără valoare nouă nu spunem niciodată „gata”
    else if (mgdl < 70 && measured >= until_ - 5 * 60'000) { waiting_ = false; ++round_; }  // tot mică: nu mai așteptăm încă o măsurătoare
    else if (mgdl < 70 || measured < until_ || alarm_low) v.step = LowStep::Recheck;  // măsurată înainte să treacă timpul, sau alarma încă sună
    else v.step = LowStep::Done;
  }
  v.round = round_;
  return v;
}
