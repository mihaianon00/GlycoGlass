// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/pieces.h"
// Panourile temei Spațial: „Azi”, centrul de comandă și pastila cu butoane; și înclinarea celor din margini.
bool space_piece(PieceKind); void draw_space_piece(Canvas&, RectF, PieceKind, const Snapshot&, const Settings&, const Theme&, Look, int64_t now); std::wstring space_signature(PieceKind, const Snapshot&, const Settings&, Look, int64_t now);
enum SpaceHit { kSpaceMusic = 0, kSpaceWifi, kSpaceBt, kSpaceMore, kSpaceSound = 100, kSpaceKey = 1000 }; int space_hit(PieceKind, float w, float h, float x, float y);  // -1: nimic; Sound + procente; Key + a câta miime din lățime
std::vector<int> space_keys(const Settings&);  // ce buton stă în fiecare loc: sloturile HUD-ului (0..7), apoi biroul, grupurile și ajutorul
float space_tilt(const Widget&, const Theme&);  // cât se strânge o margine: > 0 cea din dreapta, < 0 cea din stânga
inline float tilt_scale(float u, float q) { return 1 - (q > 0 ? q * u : -q * (1 - u)); }  // u: 0..1 de la stânga la dreapta
void tilt_pixels(std::vector<uint32_t>& px, int w, int h, float q); void draw_sheen(Canvas&, RectF, float radius);  // lumina de pe sticlă
