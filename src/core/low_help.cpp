// SPDX-License-Identifier: GPL-3.0-only
#include "core/low_help.h"
static constexpr int64_t kWait = 15 * 60'000;
void LowHelp::start(int64_t) { waiting_ = false; round_ = 1; }
void LowHelp::took_carbs(int64_t now) { waiting_ = true; until_ = now + kWait; }
LowView LowHelp::view(int mgdl, bool fresh, int64_t now) {
  LowView v; v.urgent = mgdl > 0 && mgdl < 54;
  if (waiting_) {
    if (now < until_) { v.step = LowStep::Waiting; v.seconds_left = int((until_ - now + 999) / 1000); }
    else if (!fresh || mgdl <= 0) v.step = LowStep::Recheck;  // fără valoare nouă nu spunem niciodată „gata”
    else if (mgdl >= 70) v.step = LowStep::Done;
    else { waiting_ = false; ++round_; }
  }
  v.round = round_;
  return v;
}
