// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ui/canvas.h"
// Semnele mici din ferestrele noastre, desenate de noi, pe o plasă de 24.
enum class Sym { Back, Next, Grid, List, Search, NewFolder, Home, Desktop, Doc, Down, Picture, Music, Film, Laptop, Disc, Bin, Folder, Drop, Fork, Bill, School };
void draw_symbol(Canvas&, Sym, RectF, float size, uint32_t color, float width = 1.8f);
