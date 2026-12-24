// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/reading.h"
#include <optional>
#include <span>

std::optional<int> delta5(std::span<const Reading> h);                            // față de citirea de acum ~5 minute
std::optional<double> slope_per_min(std::span<const Reading> h, int window_min);  // cele mai mici pătrate, min. 3 citiri
// Estimarea pentru ora now_ms + 15 minute; limitată la 20..500. Valorile noi cântăresc mai mult, iar cele de 25 de minute nimic, deci nu sare
// când o valoare iese din calcul. Tace când nu se poate avea încredere: valoare de peste 10 minute, valori împrăștiate, sau tocmai s-a schimbat sensul.
std::optional<int> predict15(std::span<const Reading> h, int64_t now_ms);
struct DayStats { int in_range_pct, above_pct, below_pct, mean; };
int minutes_below(std::span<const Reading>, int limit);  // cât a stat sub prag; o pauză în date nu se socotește
std::optional<DayStats> day_stats(std::span<const Reading> h, int lo, int hi);
