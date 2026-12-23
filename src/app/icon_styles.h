// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/icon_tile.h"
#include "core/settings.h"
// Felul în care arată iconițele. Own: cum le-a făcut fiecare program; celelalte le așază pe forma noastră.
// Crystal: sticlă colorată prin care se vede; Hud: rotunde, ca butoanele HUD-ului din tema aleasă; Tint: toate în culoarea temei.
// Pets, Blocks, Candy: pentru copii; Led, Pixel, Arcade: pentru jucători.
enum class IconStyle { Own, Glass, Neon, Plain, Crystal, Hud, Tint, Pets, Blocks, Candy, Led, Pixel, Arcade };
inline constexpr int kIconStyles = 13; const std::string& icon_style_id(IconStyle);  // numele din setări
IconStyle icon_style(const Settings&, const Theme&);  // ce a ales omul; altfel cel al temei
Picture style_icon(const Picture&, IconStyle, int px, const Theme& = find_theme(""));
const Picture& own_icon_as(const std::string& name, IconStyle, const Theme& = find_theme(""));  // desenele noastre, în același stil; se țin minte
void forget_own_icons();  // la schimbarea temei: cele vechi nu mai ocupă memorie
