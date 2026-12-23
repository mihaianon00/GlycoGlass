// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <optional>
#include <string>
// Mementouri scurte, toate oprite până le pornește omul. Tac la alarmă, la glicemie mică, în joc și pe tot ecranul.
enum class Tip { Water, Move, Feet, Site, Sweet, Sleep, Checks, Mood }; inline constexpr int kTips = 8;
struct TipSettings { bool on = false; unsigned which = 0; int water_h = 2, sit_min = 45, from = 8, to = 21; bool operator==(const TipSettings&) const = default; };  // which: câte un bit pentru fiecare; from, to: între ce ore
unsigned recommended_tips(const std::string& theme);  // ce propunem la fiecare temă
struct TipMoment { int64_t now = 0; int minute = 0, date = 0, weekday = 0, day = 1; bool here = true, calm = true, can_move = true, insulin = true; };  // minute: de la miezul nopții; weekday: 0 duminica; here: omul e la laptop; calm: nicio alarmă, niciun joc
class TipClock {
 public:
  std::optional<Tip> step(const TipSettings&, const TipMoment&);  // ce e de arătat acum; un singur lucru odată
  void later(int64_t now); std::string save() const; void load(const std::string&);
 private:
  struct Last { int64_t at = 0; int date = 0; }; Last last_[kTips]; int64_t shown_ = 0, begin_ = 0, seen_ = 0, away_ = 0, sat_ = 0, hold_ = 0; std::optional<Tip> tip_; int begin_date_ = 0;
};
enum class TipTone { Plain, Kid, Game }; TipTone tone_of(const std::string& theme); struct TipText { const wchar_t *head, *line; }; TipText tip_text(Tip, TipTone);
