// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/reading.h"
#include <optional>
#include <span>

std::optional<int> delta5(std::span<const Reading> h);                            // față de citirea de acum ~5 minute
std::optional<double> slope_per_min(std::span<const Reading> h, int window_min);  // cele mai mici pătrate, min. 3 citiri
std::optional<int> predict15(std::span<const Reading> h);  // dreapta pe ultimele 20 min; limitat la 20..500
struct DayStats { int in_range_pct, above_pct, below_pct, mean; };
std::optional<DayStats> day_stats(std::span<const Reading> h, int lo, int hi);
