// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/live.h"
#include "app/pieces.h"
#include "ui/canvas.h"
// Desenele temei Holo: linii subțiri, colțuri tăiate, inelul cu glicemia. Nimic nu se mișcă, deci nu consumă.
inline constexpr float kCut = 14;
void cut_corners(std::vector<uint32_t>& px, int stride, RectI, int cut);  // colțul din stânga sus și cel din dreapta jos
void draw_frame(Canvas&, RectF, const Theme&, float cut = kCut);
float ring_part(int mgdl, int target_lo, int target_hi);  // 0..1 de-a lungul inelului; ținta stă mereu la mijloc
void draw_ring(Canvas&, RectF, const Snapshot&, const Settings&, const Theme&, Look, int64_t now);
void draw_state(Canvas&, RectF, const SysInfo&, const Theme&);
void draw_notes(Canvas&, RectF, const Notices*, const Theme&, bool hidden, int64_t now);
std::vector<uint32_t> draw_space(int w, int h);  // fundalul: spațiu adânc, cu stele
