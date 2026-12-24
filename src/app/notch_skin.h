// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
#include "ui/canvas.h"
#include <span>
// Haina barei de sus și a notch-ului la fiecare temă: lemn la Copii, petale la Flori, zăpadă și luminițe la Crăciun, neon la Jucători. Celelalte rămân negre, ca pe macOS.
struct NotchSkin { bool own = false; float drop = 0; uint32_t card = 0x111922FF, row = 0x1B2632FF, hot = 0x24313FFF; bool top = true; };  // drop: cât atârnă podoabele sub conținut
Theme notch_look(const Settings&); NotchSkin notch_skin(const Theme&); void draw_notch_body(Canvas&, const Theme&, float radius);
using Gap = std::pair<float, float>; bool draw_top_skin(Canvas&, const Theme&, std::span<const Gap> gaps);  // gaps: locurile fără scris, unde stau podoabele; fals: tema nu are haină proprie
void draw_heart(Canvas&, Pt, float k, float degrees = 0); void draw_leaf(Canvas&, Pt, float k, float degrees); void draw_flower(Canvas&, Pt, float k, uint32_t color, float degrees = 0); void draw_light(Canvas&, Pt, int color);  // podoabele temelor; draw_light: un beculeț
