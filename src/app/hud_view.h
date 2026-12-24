// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/pieces.h"
#include <optional>
// HUD-ul: glicemia la mijloc, opt butoane rotunde în jur. Se desenează pe o plasă de 1060 x 730, oricât de mare e pe ecran.
inline constexpr float kHudW = 1060, kHudH = 730; inline constexpr Pt kHudMid{530, 365};
enum class HudStyle { Glass, Winter, Neon, Flowers, Leaves, Kids, Game }; HudStyle hud_style(const Theme&);
struct HudItem { HudKey key = HudKey::None; std::wstring name, sub; float part = 0; int count = 0; bool alert = false; std::wstring target; };  // part: cât din inel e plin; alert: ceva nu e în regulă
std::vector<HudItem> hud_items(const Settings&, const Snapshot&, const Look&, int64_t now);  // mereu kHudSlots
Pt hud_spot(size_t slot); inline constexpr float kHudButton = 46;
struct HudFit { float k, x, y; Pt to(Pt p) const { return {x + p.x * k, y + p.y * k}; } }; HudFit hud_fit(RectF);  // locul plasei într-un dreptunghi
inline constexpr int kHudNothing = -1, kHudCore = 100, kHudClose = 101, kHudDesk = 102, kHudHelp = 103, kHudGroups = 104, kHudLink = 105; struct HudFoot { bool desk = false, groups = false, help = false, close = false, link = false; int count() const { return desk + groups + help + close + link; } }; HudFoot hud_foot(const Settings&, bool raised);  // butoanele de jos; la Copii ajutorul e butonul mare roșu, grupurile lipsesc, iar „Conectare” apare numai cât nu e legat nimic
int hud_hit(RectF, float x, float y, const std::vector<HudItem>&, HudFoot = {});
Pt hud_pill(int which, HudFoot);  // mijlocul butonului de jos: kHudDesk, kHudGroups, kHudHelp sau kHudClose
void draw_ornament(Canvas&, Pt, float k, HudStyle);  // cununa din jurul glicemiei; stă în fereastra ei, ca să se poată roti
inline constexpr float kOrnament = 306;              // raza ei
void draw_hud(Canvas&, RectF, const std::vector<HudItem>&, const Snapshot&, const Settings&, const Theme&, Look, int64_t now, bool ornament);
void draw_hud_button(Canvas&, Pt, const HudItem&, size_t slot, const Theme&, bool hot, float turn);  // turn: cât s-au rotit inelele, în grade
void draw_petals(Canvas&, Pt, float r, int tone); void draw_leaves(Canvas&, Pt, float r); void draw_cap_ring(Canvas&, Pt top, float k); void draw_wood_rim(Canvas&, Pt, float r, float w);  // podoabele butoanelor, folosite și la iconițe
void draw_fallen_petal(Canvas&, Pt, float r, float deg, int tone); void draw_sprig(Canvas&, RectF bar, const Theme&);  // flori sau frunze pe colțurile barei
const char* key_path(HudKey);  // semnul unui buton, pe o plasă de 24
std::wstring spaced(const std::wstring&);            // litere rărite
