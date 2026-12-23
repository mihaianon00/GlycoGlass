// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <deque>
// Cel mult 5 reporniri pe oră; apoi un mesaj clar în loc de reporniri fără sfârșit.
class RestartBudget {
 public:
  bool allow(int64_t now_ms) { while (!t_.empty() && now_ms - t_.front() >= 3'600'000) t_.pop_front(); if (t_.size() >= 5) return false; t_.push_back(now_ms); return true; }
 private:
  std::deque<int64_t> t_;
};
