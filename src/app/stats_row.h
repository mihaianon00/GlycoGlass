// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/live.h"
#include "core/theme.h"
#include "ui/canvas.h"
// Starea calculatorului pe un rând subțire: procesor, placă video, memorie, disc, baterie. Stă sub bara din mijloc la Jucători și în banda din timpul jocului.
struct StatCell { std::wstring name, value, widest; int level = -1; bool warn = false; };  // level: 0..100 pentru linia de sub cifră; widest: locul rămâne același când se schimbă cifra
std::vector<StatCell> stat_cells(const SysInfo&, bool battery); std::wstring stat_signature(const SysInfo&, bool battery);
inline constexpr float kStatsH = 17; float stats_width(Canvas&, const std::vector<StatCell>&); void draw_stats(Canvas&, RectF, const std::vector<StatCell>&, const Theme&);
