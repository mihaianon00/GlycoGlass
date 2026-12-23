// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
class FocusTimer {
 public:
  void minutes(int m); int minutes() const { return min_; } void toggle(int64_t now); void reset(); bool running() const { return end_ != 0; }
  bool active() const { return running() || left_ != 0; } int64_t left(int64_t now) const; double part(int64_t now) const;  // cât a rămas, 0..1
  bool finished(int64_t now);  // adevărat o singură dată, când s-a terminat
 private:
  int min_ = 25; int64_t end_ = 0, left_ = 0;
};
