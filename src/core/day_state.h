// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <string>
// Ce ține numai de ziua de azi: stelele copilului și „am ceva dulce lângă mine”. Se golește singur la miezul nopții.
struct DayState { int date = 0; unsigned stars = 0; int64_t sweet_ms = 0; bool operator==(const DayState&) const = default;
  void roll(int today) { if (date != today) *this = {today, 0, 0}; } bool sweet(int64_t now) const { return sweet_ms > 0 && now >= sweet_ms - 120'000 /* fereastra poate avea ora de la ultima bătaie */ && now - sweet_ms < 4 * 3'600'000ll; } int count() const { int n = 0; for (unsigned v = stars; v; v >>= 1) n += v & 1; return n; } };
std::string save_day(const DayState&); DayState read_day(const std::string&);  // un fișier stricat înseamnă o zi goală
// Cât ții jocul în față. O întrerupere scurtă nu oprește ceasul; după zece minute se ia de la capăt.
class PlayClock {
 public:
  void tick(bool playing, int64_t now); int64_t total() const { return total_; } bool playing() const { return playing_; }
  int pause_in(int every_min) const; bool due(int every_min);  // în câte minute vine pauza, -1 dacă e oprită; due: adevărat o singură dată la fiecare pauză
 private:
  int64_t total_ = 0, last_ = 0, seen_ = 0; int told_ = 0; bool playing_ = false;
};
