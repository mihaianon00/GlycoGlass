// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/geometry.h"
#include "core/settings.h"
#include <windows.h>
#include <vector>
// Unde stă fiecare bucată din bară. Numai calcule, fără ferestre. Unități logice; 0 = marginea stângă a ecranului.
struct BarIn { std::vector<float> left, right; std::vector<int> left_rank, right_rank; int apps = 0; float icon = 46, screen = 1536, mouse = -1, zoom = 0, gap = 8; int gap_after = -1; std::vector<bool> under = {}; };  // rank: 0 nu se scoate niciodată, mai mare = se scoate mai repede; zoom 0..1; gap_after: linia dintre fixate și restul; under: piesa din stânga stă sub cea dinainte, pe aceeași coloană
struct BarOut { std::vector<RectF> left, right, icons; RectF tray; float icon = 46, x0 = 0, x1 = 0; };  // lățime 0 = nu a încăput; y = 0 este susul barei
inline constexpr float kBarH = 64, kBarGap = 9, kIconGap = 8, kPad = 14;
BarOut layout_bar(const BarIn&); bool crowded(const BarIn&);  // crowded: nici cu iconițe de 34 și fără ceas și baterie nu încape tot
// Aceeași așezare pe orice margine: x merge de-a lungul barei, y = 0 e marginea ei dinspre mijlocul ecranului.
constexpr bool tall(BarSide s) { return s == BarSide::Left || s == BarSide::Right; }
RectF on_side(BarSide, RectF);
RectI beside(BarSide, POINT at, SIZE, RectI screen, int gap);  // o fereastră lipită de bară, dinspre mijlocul ecranului, ținută pe ecran
RectI without_bar(BarSide, RectI, int px); RectI overlap(RectI, RectI);
int icon_at(const BarOut&, float x);  // -1 = niciuna
