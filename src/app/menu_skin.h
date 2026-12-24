// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/geometry.h"
#include "core/theme.h"
#include "ui/canvas.h"
// Haina meniului: fiecare temă își desenează meniul ei. Locul din jur e pentru podoabele care ies din ramă.
struct MenuSkin { float top = 0, bottom = 0, side = 0, radius = 16; bool glass = false; };  // glass: sub desen stă sticla mată cu fundalul
MenuSkin menu_skin(const Theme&); void draw_menu_back(Canvas&, const Theme&); void draw_menu_front(Canvas&, const Theme&);  // front: podoabele de peste colțuri
void draw_menu_hot(Canvas&, RectF row, const Theme&); void draw_menu_glyph(Canvas&, RectF, wchar_t, const Theme&, int nth, uint32_t color);  // rândul de sub mouse; semnul rândului
