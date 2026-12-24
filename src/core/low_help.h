// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>

enum class LowStep { TakeCarbs, Waiting, Recheck, Done };
struct LowView { LowStep step = LowStep::TakeCarbs; int seconds_left = 0; int round = 1; bool urgent = false; bool operator==(const LowView&) const = default; };

// Regula 15-15. mgdl = 0 înseamnă „nu știm”. „Gata” cere o valoare măsurată după cele 15 minute și alarma stinsă.
class LowHelp {
 public:
  void start(int64_t now_ms);
  void took_carbs(int64_t now_ms);
  LowView view(int mgdl, int64_t measured_ms, bool fresh, bool alarm_low, int64_t now_ms);
  void clock_moved(int64_t by_ms) { until_ += by_ms; }

 private:
  bool waiting_ = false;
  int64_t until_ = 0;
  int round_ = 1;
};
