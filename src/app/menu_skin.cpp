// SPDX-License-Identifier: GPL-3.0-only
#include "app/menu_skin.h"
#include "app/christmas.h"
#include "app/hud_fun.h"
#include "app/notch_skin.h"
#include "app/play_pieces.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <vector>
using P = std::pair<float, uint32_t>;
MenuSkin menu_skin(const Theme& t) {
  if (t.id == "copii") return {27, 6, 6, 24}; if (t.id == "flori") return {12, 10, 8, 20}; if (t.id == "craciun") return {8, 13, 6, 16}; if (t.id == "jungla") return {10, 8, 8, 18}; if (t.id == "jucatori") return {3, 3, 3, 0}; if (t.id == "spatial") return {0, 0, 0, 22, true}; return {0, 0, 0, 16, true};
}
static RectF body(const Canvas& c, const MenuSkin& k) { return {k.side, k.top, c.w() - 2 * k.side, c.h() - k.top - k.bottom}; }
static std::string round_box(RectF b, float r) { return std::format("M{} {}H{}Q{} {} {} {}V{}Q{} {} {} {}H{}Q{} {} {} {}V{}Q{} {} {} {}Z", b.x + r, b.y, b.x + b.w - r, b.x + b.w, b.y, b.x + b.w, b.y + r, b.y + b.h - r, b.x + b.w, b.y + b.h, b.x + b.w - r, b.y + b.h, b.x + r, b.x, b.y + b.h, b.x, b.y + b.h - r, b.y + r, b.x, b.y, b.x + r, b.y); }
static std::string cut_box(RectF b, float q) { return std::format("M{} {}H{}L{} {}V{}L{} {}H{}L{} {}V{}Z", b.x + q, b.y, b.x + b.w - q, b.x + b.w, b.y + q, b.y + b.h - q, b.x + b.w - q, b.y + b.h, b.x + q, b.x, b.y + b.h - q, b.y + q); }
void draw_menu_back(Canvas& c, const Theme& t) {
  auto k = menu_skin(t); auto b = body(c, k); float R = b.x + b.w, B = b.y + b.h;
  if (t.id == "copii") {  // o ramă de lemn cu urechi de ursuleț
    for (float x : {b.x + 34, R - 34}) { c.circle({x, b.y - 6}, 19, 0x8F5730FF); c.circle({x, b.y - 6}, 16.8f, 0xC98A50FF); c.circle({x, b.y - 5}, 10, 0xF7C9B8FF); }
    c.shape(round_box({b.x - 5, b.y - 5, b.w + 10, b.h + 10}, k.radius + 5), 0x8F5730FF); const P v[] = {{0.f, 0xD9985AFF}, {1.f, 0xB9763FFF}}; c.shape(round_box({b.x - 3.4f, b.y - 3.4f, b.w + 6.8f, b.h + 6.8f}, k.radius + 3.4f), v, b.y, B); const P in[] = {{0.f, 0xFFFBEEFF}, {1.f, 0xFFF3D6FF}}; c.shape(round_box({b.x + 1, b.y + 1, b.w - 2, b.h - 2}, k.radius - 1), in, b.y, B); return; }
  if (t.id == "flori") {  // margine din petale
    static const uint32_t petal[] = {0xF4A3C9FF, 0xCBAEF4FF, 0xF9C2DAFF}; int i = 0; auto run = [&](Pt a, Pt z) { float d = std::hypot(z.x - a.x, z.y - a.y); int n = std::max(1, int(d / 11)); for (int q = 0; q < n; ++q) c.circle({a.x + (z.x - a.x) * float(q) / float(n), a.y + (z.y - a.y) * float(q) / float(n)}, 6.6f, petal[i++ % 3]); }; float r = 7, l = b.x + 2, u = b.y + 2, e = R - 2, d = B - 2;
    run({l + r, u}, {e - r, u}); run({e - r, u}, {e, u + r}); run({e, u + r}, {e, d - r}); run({e, d - r}, {e - r, d}); run({e - r, d}, {l + r, d}); run({l + r, d}, {l, d - r}); run({l, d - r}, {l, u + r}); run({l, u + r}, {l + r, u}); const P v[] = {{0.f, 0xFFFBFDFF}, {.55f, 0xFDEDF5FF}, {1.f, 0xF7E2F6FF}}; c.shape(round_box(b, 15), v, b.y, B); c.shape(round_box({b.x + .6f, b.y + .6f, b.w - 1.2f, b.h - 1.2f}, 14.5f), 0, 0xE79AC080, 1); return; }
  if (t.id == "craciun") {  // noapte de brad, zăpadă pe marginea de sus și beculețe jos
    const P v[] = {{0.f, 0x0F4636FF}, {1.f, 0x07241BFF}}; c.shape(round_box(b, k.radius), v, b.y, B); for (int i = 0; i < 14; ++i) { float x = b.x + b.w * .74f + float(i * 71 % 97) / 97 * (b.w * .26f - 12), y = b.y + 18 + float(i * 43 % 89) / 89 * (b.h - 34); if (i % 5 == 0 && i) draw_flake(c, {x, y}, 6, float(i) * 14); else c.circle({x, y}, 1.1f + float(i % 3) * .5f, 0xFFFFFF30); }
    float from = b.x + 10, to = R - 10; int n = std::max(4, int((to - from) / 30)); std::vector<Pt> w; for (int i = 0; i <= n * 6; ++i) w.push_back({from + (to - from) * float(i) / float(n * 6), B - 1 + 3.5f * std::sin(float(i % 6) / 6 * 3.14159f)}); c.path(w, 0x3B8A6BFF, 1.2f); for (int i = 0; i < n; ++i) draw_light(c, {from + (to - from) * (float(i) + .5f) / float(n), B + 7}, i); return; }
  if (t.id == "jungla") { const P v[] = {{0.f, 0x0E4A32FF}, {1.f, 0x062218FF}}; c.shape(round_box(b, k.radius), v, b.y, B); c.shape(round_box({b.x + .7f, b.y + .7f, b.w - 1.4f, b.h - 1.4f}, k.radius - .7f), 0, 0x6FD48A70, 1.3f); for (int i = 0; i < 9; ++i) { Pt m{b.x + b.w * .74f + float(i * 61 % 83) / 83 * (b.w * .26f - 14), b.y + 20 + float(i * 37 % 71) / 71 * (b.h - 40)}; c.glow(m, 7, 0xF6DE6A38); c.circle(m, 1.1f, 0xF6DE6A90); } return; }
  if (t.id == "jucatori") {  // colțuri tăiate și două linii de neon
    float q = 14; const P v[] = {{0.f, 0x1B2030FF}, {1.f, 0x090A0FFF}}; c.shape(cut_box(b, q), v, b.y, B); for (float y = b.y + 6; y < B - 6; y += 4) c.fill({b.x + 4, y, b.w - 8, 1}, 0, 0xFFFFFF07); Pt a[] = {{b.x, B - q - 40}, {b.x, b.y + q}, {b.x + q, b.y}, {R - 60, b.y}}, z[] = {{R, b.y + q + 40}, {R, B - q}, {R - q, B}, {b.x + 60, B}}; for (auto [p, col] : {std::pair{std::span<const Pt>(a), t.accent}, {std::span<const Pt>(z), t.second}}) { c.path(p, with_alpha(col, .20f), 6); c.path(p, col, 1.8f); }
    for (int i = 0; i < 4; ++i) c.fill({R - 50 + float(i) * 9, b.y - 1, 6, 2.6f}, 0, i < 3 ? t.accent : with_alpha(t.accent, .35f)); return; }
  const bool space = t.id == "spatial"; if (space) { const P v[] = {{0.f, 0x5A46B4B8}, {1.f, 0x7A4BB0A0}}; c.shape(round_box(b, k.radius), v, b.y, B); }
  const P shine[] = {{0.f, 0xFFFFFF2E}, {1.f, 0xFFFFFF00}}; c.shape(round_box({b.x + 1, b.y + 1, b.w - 2, std::min(46.f, b.h / 2)}, k.radius - 1), shine, b.y, b.y + std::min(46.f, b.h / 2)); c.shape(round_box({b.x + .7f, b.y + .7f, b.w - 1.4f, b.h - 1.4f}, k.radius - .7f), 0, space ? 0xFFFFFF70 : 0xFFFFFF5A, 1.2f);  // sticla prinde lumina sus
}
void draw_menu_front(Canvas& c, const Theme& t) {
  auto k = menu_skin(t); auto b = body(c, k); float R = b.x + b.w, B = b.y + b.h; if (t.id == "copii") { draw_star(c, {b.x + 9, B - 7}, .60f, StarLook::Gold); draw_heart(c, {R - 9, B - 6}, .86f, 14); return; }
  if (t.id == "flori") { draw_leaf(c, {b.x + 21, b.y + 1}, .84f, 66); draw_leaf(c, {b.x + 2, b.y + 20}, .74f, 20); draw_flower(c, {b.x + 7, b.y + 5}, 1.34f, 0xF27FB2FF, 10); draw_leaf(c, {R - 21, B - 1}, .84f, 66); draw_leaf(c, {R - 2, B - 19}, .70f, 16); draw_flower(c, {R - 7, B - 5}, 1.26f, 0xB48CF0FF, -10); return; }
  if (t.id == "craciun") { int n = int((b.w - 12) / 6); for (int i = 0; i <= n; ++i) { float q = float(i) / float(n), x = b.x + 6 + (b.w - 12) * q; c.circle({x, b.y + (i == 0 || i == n ? 2.f : .4f)}, 3.4f + 1.9f * std::fabs(std::sin(float(i) * 1.7f)), 0xF7FBFFFF); } return; }
  if (t.id == "jungla") { for (auto [x, y, z, d] : {std::tuple{12.f, -1.f, 1.24f, 52.f}, {1.f, 13.f, 1.10f, 12.f}, {25.f, -2.f, .90f, 76.f}, {3.f, 2.f, 1.30f, -34.f}}) { draw_leaf(c, {b.x + x, b.y + y}, z, d); draw_leaf(c, {R - x, B - y}, z * .9f, d); } }
}
void draw_menu_hot(Canvas& c, RectF r, const Theme& t) {
  auto pill = [&](float rad, uint32_t a, uint32_t z, uint32_t edge) { const P v[] = {{0.f, a}, {1.f, z}}; c.shape(round_box(r, rad), v, r.y, r.y + r.h); if (edge) c.shape(round_box({r.x + .6f, r.y + .6f, r.w - 1.2f, r.h - 1.2f}, rad - .6f), 0, edge, 1.1f); };
  if (t.id == "copii") { pill(r.h / 2, 0xFFE28AFF, 0xFFD05EFF, 0xF0B23CFF); draw_star(c, {r.x + r.w - 17, r.y + r.h / 2}, .46f, StarLook::Gold); return; } if (t.id == "flori") { pill(r.h / 2, 0xFBD3E5FF, 0xEBD3FAFF, 0xF4A3C9FF); draw_flower(c, {r.x + r.w - 17, r.y + r.h / 2}, .74f, 0xF27FB2FF); return; }
  if (t.id == "craciun") { pill(11, 0xFFC94D42, 0xFFC94D26, 0xFFC94DB0); draw_flake(c, {r.x + r.w - 17, r.y + r.h / 2}, 6.5f); return; } if (t.id == "jungla") { pill(11, 0x46C85A66, 0x23A06A4C, 0x8BE59AA0); draw_leaf(c, {r.x + r.w - 17, r.y + r.h / 2}, .84f, 52); return; }
  if (t.id == "jucatori") { c.shape(std::format("M{} {}H{}L{} {}H{}Z", r.x, r.y + 2, r.x + r.w, r.x + r.w - 12, r.y + r.h - 2, r.x), with_alpha(t.accent, .20f)); c.fill({r.x, r.y + 2, 3, r.h - 4}, 0, t.accent); c.fill({r.x - 2, r.y, 7, r.h}, 3, with_alpha(t.accent, .20f)); return; } if (t.id == "spatial") { pill(r.h / 2, 0x9C6BFFD8, 0xD468C8D0, 0xFFFFFF70); return; }
  pill(10, 0xFFFFFF44, 0xFFFFFF22, 0xFFFFFF50);
}
void draw_menu_glyph(Canvas& c, RectF r, wchar_t g, const Theme& t, int n, uint32_t col) {
  Pt m{r.x + r.w / 2, r.y + r.h / 2}; if (t.id == "copii") { static const uint32_t v[] = {0xFF8A5CFF, 0x4DB4F0FF, 0x5CC46AFF, 0xF2A72EFF, 0xA57BEAFF}; c.circle(m, 13, v[n % 5]); c.glyph(g, r, 14, 0xFFFFFFFF); return; }
  if (t.id == "spatial") { c.circle(m, 13, 0xFFFFFF24); c.glyph(g, r, 14, col); return; } if (t.id == "flori") { static const uint32_t v[] = {0xD9578FFF, 0x9A6BE0FF}; c.glyph(g, r, 15.5f, v[n % 2]); return; } if (t.id == "craciun") { c.glyph(g, r, 15.5f, 0xFFD777FF); return; } if (t.id == "jungla") { c.glyph(g, r, 15.5f, 0xA9F0B4FF); return; } if (t.id == "jucatori") { c.glyph(g, r, 15.5f, n % 2 ? t.second : t.accent); return; } c.glyph(g, r, 15.5f, with_alpha(col, .95f));
}
