// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <string>
// Ce ține numai de ziua de azi: stelele copilului și „am ceva dulce lângă mine”. Se golește singur la miezul nopții; numărul de stele strânse rămâne.
struct DayState { int date = 0; unsigned stars = 0; int64_t sweet_ms = 0; unsigned asked = 0; int total = 0; int64_t forgot_ms = 0; bool operator==(const DayState&) const = default;  // stars: date de un adult; asked: cerute de copil; forgot_ms: când s-a spus că s-a uitat codul
  void roll(int today) { if (date != today) *this = {today, 0, 0, 0, total, forgot_ms}; } bool sweet(int64_t now) const { return sweet_ms > 0 && now >= sweet_ms - 120'000 /* fereastra poate avea ora de la ultima bătaie */ && now - sweet_ms < 4 * 3'600'000ll; }
  static int bits(unsigned v) { int n = 0; for (; v; v >>= 1) n += v & 1; return n; } int count() const { return bits(stars); } int waiting() const { return bits(asked); }
  bool ask(int i) { unsigned b = 1u << i; if (stars & b) return false; asked ^= b; return (asked & b) != 0; }  // copilul numai cere; a doua apăsare retrage cererea
  void give(int i, bool on) { unsigned b = 1u << i; if (((stars & b) != 0) != on) { stars ^= b; total += on ? 1 : -1; if (total < 0) total = 0; } asked &= ~b; } };  // numai din panoul adultului
// Codul adultului: după cinci greșeli așteaptă un minut. Uitat, se poate alege altul abia după o zi.
struct CodeGate { enum class R { Open, Wrong, Wait }; int wrong = 0; int64_t until = 0; R check(const std::string& given, const std::string& real, int64_t now); }; bool good_code(const std::string&); bool may_choose_code(bool has, int64_t forgot_ms, int64_t now);
int next_medal(int total);  // la câte stele vine următoarea medalie
std::string save_day(const DayState&); DayState read_day(const std::string&);  // un fișier stricat înseamnă o zi goală
// Cât ții jocul în față. O întrerupere scurtă nu oprește ceasul; după zece minute se ia de la capăt.
class PlayClock {
 public:
  void tick(bool playing, int64_t now); int64_t total() const { return total_; } bool playing() const { return playing_; }
  int pause_in(int every_min) const; bool due(int every_min);  // în câte minute vine pauza, -1 dacă e oprită; due: adevărat o singură dată la fiecare pauză
 private:
  int64_t total_ = 0, last_ = 0, seen_ = 0; int told_ = 0; bool playing_ = false;
};
