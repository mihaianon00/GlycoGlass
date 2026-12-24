// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/theme_view.h"
#include "ui/palette.h"
static double read_ratio(uint32_t a, uint32_t b) { double x = luminance_of(a >> 8), y = luminance_of(b >> 8); return (std::max(x, y) + .05) / (std::min(x, y) + .05); }
TEST(colors_buttons_are_not_health) {  // unde butoanele erau verde-mentă: verdele spune numai „în țintă”, iar ce apeși e albastru
  for (auto id : {"sticla", "spatial", "craciun"}) { auto t = find_theme(id); auto g = t.ok >> 16 & 255, r = t.ok >> 24 & 255, b = t.ok >> 8 & 255; CHECK(g > r && g > b + 40);  // verde adevărat, nu turcoaz
    for (auto x : {t.pick, t.pick2, t.mark}) CHECK((x >> 8 & 255) > (x >> 16 & 255) && (x >> 8 & 255) > (x >> 24 & 255)); double a = read_ratio(t.on_pick, t.pick2), c = read_ratio(t.on_pick, t.pick), m = read_ratio(t.mark, 0x14202FFF), o = read_ratio(t.ok, 0x14202FFF); if (a < 4.5 || c < 3.1 || m < 4.5 || o < 4.5) printf("  %s: buton %.1f/%.1f, semn %.1f, verde %.1f\n", id, c, a, m, o); CHECK(a >= 4.5 && c >= 3.1 && m >= 4.5 && o >= 4.5); } }
TEST(colors_other_themes_keep_theirs) {  // cerut anume: celelalte teme nu se schimbă
  struct { const char* id; uint32_t ok, on; } v[] = {{"flori", 0x0A6E55FF, 0xFFFFFFFF}, {"jungla", 0x9DF57AFF, 0x06201CFF}, {"copii", 0x07663DFF, 0xFFFFFFFF}, {"jucatori", 0x4DFFA0FF, 0x06201CFF}}; for (auto& x : v) { auto t = find_theme(x.id); CHECK(t.ok == x.ok && t.pick == x.ok && t.pick2 == x.ok && t.mark == x.ok && t.on_pick == x.on); auto n = night(t); CHECK(n.pick == n.ok && n.mark == n.ok && n.on_pick == n.on); } }
