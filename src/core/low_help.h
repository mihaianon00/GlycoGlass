// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>

enum class LowStep { TakeCarbs, Waiting, Recheck, Done };
struct LowView { LowStep step = LowStep::TakeCarbs; int seconds_left = 0; int round = 1; bool urgent = false; bool operator==(const LowView&) const = default; };

// Regula 15-15. mgdl = 0 înseamnă „nu știm”.
class LowHelp {
 public:
  void start(int64_t now_ms);
  void took_carbs(int64_t now_ms);
  LowView view(int mgdl, bool fresh, int64_t now_ms);

 private:
  bool waiting_ = false;
  int64_t until_ = 0;
  int round_ = 1;
};
