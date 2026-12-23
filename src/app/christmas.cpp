// SPDX-License-Identifier: GPL-3.0-only
#include "app/christmas.h"
#include <algorithm>
#include <cmath>
#include <format>
using std::format;
struct Dice { int64_t q; float operator()() { q = q * 16807 % 2147483647; return float(double(q) / 2147483647); } };  // același șir ca în macheta aprobată
void draw_fir(Canvas& c, Pt p, float k, uint32_t col) {
  c.push(p, k); c.fill({-7, -14, 14, 22}, 0, 0x3B2A26FF);
  for (auto [y, w, h] : {std::tuple{0.f, 74.f, 86.f}, {-46.f, 60.f, 74.f}, {-88.f, 44.f, 62.f}}) {
    c.shape(format("M0 {}L{} {}Q{} {} 0 {}T{} {}Z", y - h - 12, w, y - 8, w * .5f, y + 4, y - 4, -w, y - 8), col); c.shape(format("M0 {}L{} {}Q{} {} 0 {}T{} {}Z", y - h - 12, w * .55f, y - 46, w * .2f, y - 34, y - 48, -w * .55f, y - 46), 0xEAF4FFFF); }
  c.pop();
}
static void house(Canvas& c, Pt p, float k, uint32_t col) {
  c.push(p, k); c.fill({0, 0, 92, 62}, 0, col); c.shape("M-12 4L46 -46L104 4Z", 0xF2F8FFFF); c.fill({68, -48, 14, 28}, 0, col); c.fill({66, -54, 18, 8}, 4, 0xF2F8FFFF); c.fill({12, 16, 20, 20}, 2, 0xFFD77AFF); c.fill({60, 16, 20, 20}, 2, 0xFFD77AFF); c.shape("M36 62V38Q46 28 56 38V62Z", 0x5A2F28FF); c.shape("M22 16V36M12 26H32M70 16V36M60 26H80", 0, col, 2); c.pop();
}
static void deer(Canvas& c, Pt p) {
  constexpr uint32_t k = 0x1A2038FF; c.push(p); c.ellipse({0, 0}, 19, 9, k); c.shape("M14 -4L25 -20", 0, k, 8); c.ellipse({30, -22}, 8, 5, k); c.shape("M25 -26L20 -42M22 -34L13 -38M29 -27L32 -42M31 -35L39 -39", 0, k, 2.4f); c.shape("M12 6L25 17M7 7L15 21M-10 7L-22 18M-14 5L-29 12", 0, k, 3.4f); c.pop();
}
void draw_scene(Canvas& c, RectF to) {  // desenată pe 1536 x 960, apoi întinsă să umple; jos rămâne mereu zăpada
  float k = std::max(to.w / 1536, to.h / 960); c.clip(to); c.push({to.x + (to.w - 1536 * k) / 2, to.y + to.h - 960 * k}, k); Dice r{91};
  const std::pair<float, uint32_t> sky[] = {{0.f, 0x0B1840FF}, {.5f, 0x27468AFF}, {.78f, 0x8B8FC4FF}, {1.f, 0xDCB6C0FF}}; c.vertical({0, 0, 1536, 960}, sky);
  for (int i = 0; i < 110; ++i) { float x = r() * 1536, y = r() * 430, q = .6f + r() * 1.5f; c.circle({x, y}, q, with_alpha(0xFFFFFFFF, .35f + r() * .6f)); }
  c.push({140 - 800 * .72f, 262 - 200 * .72f}, .72f); c.glow({800, 200}, 230, 0xFFF6D8BF); c.circle({800, 200}, 98, 0xFFF3CFFF); c.circle({770, 176}, 16, 0xF0DFB0FF); c.circle({832, 232}, 22, 0xF0DFB0FF); constexpr uint32_t n = 0x1A2038FF;
  c.shape("M735 214Q840 214 935 176", 0, n, 1.8f); deer(c, {812, 206}); deer(c, {872, 192}); deer(c, {932, 174});
  c.push({716, 212}); c.shape("M-34 -16Q-30 12 -6 12H26Q36 8 32 -10Q22 0 8 -2L-10 -4Q-24 -2 -34 -16Z", n); c.shape("M-32 21H34Q44 18 40 8", 0, n, 3.4f); c.circle({8, -17}, 9, n); c.shape("M-4 -4Q8 -22 20 -4Z", n); c.shape("M0 -22Q6 -37 20 -26Z", n); c.circle({-16, -14}, 13, n); c.pop(); c.pop();
  c.shape("M0 620L190 440L330 570L520 410L740 610L930 460L1120 610L1300 450L1536 610V960H0Z", 0x6F83BDFF); c.shape("M190 440L240 487L208 480L186 502L150 478ZM520 410L580 465L540 458L512 480L468 458ZM930 460L978 501L942 496L918 512L886 502ZM1300 450L1354 487L1318 486L1294 506L1252 488Z", 0xEEF5FFFF);
  c.shape("M0 700Q300 600 640 690T1536 660V960H0Z", 0xC3D5F2FF); struct { float x, y, s; } far_[] = {{60, 700, .9f}, {150, 690, .7f}, {560, 690, .8f}, {1010, 690, .75f}, {1090, 700, .95f}, {930, 692, .6f}}; for (auto& q : far_) draw_fir(c, {q.x, q.y}, q.s, 0x2A5C66FF);
  c.shape("M0 770Q380 700 800 765T1536 735V960H0Z", 0xE8F1FDFF); house(c, {640, 776}, .95f, 0xA4564AFF); house(c, {760, 786}, .8f, 0x7A5A86FF); house(c, {850, 782}, .7f, 0x4F7A80FF); draw_fir(c, {30, 850}, 1.7f, 0x1C4A48FF); draw_fir(c, {560, 830}, 1.1f, 0x1C4A48FF); c.shape("M0 870Q500 800 1000 860T1536 840V960H0Z", 0xFAFDFFFF);
  c.pop(); c.unclip();
}
static int arcs(float w) { return std::max(1, int(std::lround(w / 192))); }
void draw_wire(Canvas& c, float w) { int n = arcs(w); float a = w / n; std::string d; for (int k = 0; k < n; ++k) d += format("M{} 4Q{} 62 {} 4", k * a, (k + .5f) * a, (k + 1) * a); c.shape(d, 0, 0x23423AFF, 3); }
std::vector<Bulb> bulbs(float w) {
  static constexpr uint32_t col[] = {0xFF5A4FFF, 0xFFD05AFF, 0x4FD07FFF, 0x5AB8FFFF, 0xFF8FC0FF}; std::vector<Bulb> v; int n = arcs(w); float a = w / n;
  for (int k = 0; k < n; ++k) for (int j = 1; j < 6; ++j) { float t = j / 6.f; v.push_back({{(k + t) * a, 4 * (1 - t) * (1 - t) + 124 * t * (1 - t) + 4 * t * t + 13}, col[(k * 5 + j) % 5]}); } return v;
}
void draw_bulb(Canvas& c, const Bulb& b) { c.fill({b.at.x - 3, b.at.y - 14, 6, 6}, 0, 0x23423AFF); c.ellipse(b.at, 6, 9, b.color); c.ellipse({b.at.x - 2, b.at.y - 3}, 1.6f, 3, 0xFFFFFFCC); }
void draw_bulb_glow(Canvas& c, Pt p, uint32_t col) { c.glow(p, 22, with_alpha(col, .62f)); }
void draw_santa(Canvas& c, Pt feet, float k) {
  constexpr uint32_t red = 0xD42F36FF, dark = 0x2A1D22FF, white = 0xFFFFFFFF, skin = 0xFFD9BFFF; c.push({feet.x, feet.y - kFeet * k}, k);
  c.shape("M56 40Q124 4 132 92Q134 146 66 142Z", 0x9B6A3CFF); c.shape("M70 36Q86 22 104 34", 0, 0xE8C48CFF, 7); c.shape("M-60 132Q-66 46 -26 22H26Q66 46 60 132Z", red); c.shape("M-60 124H60V142H-60Z", white); c.fill({-60, 86, 120, 15}, 0, dark); c.stroke({-15, 82, 30, 23}, 4, 0xF4C04DFF, 6); c.fill({-44, 140, 34, 24}, 9, dark); c.fill({10, 140, 34, 24}, 9, dark);
  c.shape("M48 46Q76 60 66 92", 0, 0xC0262EFF, 25); c.circle({65, 96}, 14, 0x2F7D4FFF); c.circle({0, -14}, 38, skin); c.shape("M-42 -16Q-56 44 0 66Q56 44 42 -16Q30 4 0 2Q-30 4 -42 -16Z", white); c.shape("M-26 4Q-12 -8 0 2Q12 -8 26 4Q12 16 0 8Q-12 16 -26 4Z", 0xEEF3FAFF);
  c.circle({0, -5}, 7, 0xF29A86FF); c.circle({-14, -18}, 4.4f, dark); c.circle({14, -18}, 4.4f, dark); c.circle({-24, -6}, 6, 0xF6A996CC); c.circle({24, -6}, 6, 0xF6A996CC); c.shape("M-9 14Q0 22 9 14", 0, 0xC0564BFF, 3);
  c.shape("M-40 -34Q-26 -94 26 -90Q66 -84 70 -44Q52 -62 36 -52L40 -34Z", red); c.fill({-46, -44, 92, 19}, 9.5f, white); c.circle({71, -38}, 12, white); c.pop();
}
void draw_santa_arm(Canvas& c, Pt feet, float k, float deg) {
  c.push({feet.x + kShoulder.x * k, feet.y + (kShoulder.y - kFeet) * k}, k, deg); c.push({-kShoulder.x, -kShoulder.y}); c.shape("M-48 46Q-88 40 -92 -2", 0, 0xD42F36FF, 25); c.circle({-93, -12}, 15, 0x2F7D4FFF); c.line({-108, -2}, {-78, -2}, 0xFFFFFFFF, 10); c.pop(); c.pop();
}
void draw_hat(Canvas& c, RectF i) {
  c.push({i.x + i.w * .27f, i.y + i.h * .06f}, i.w / 60 * .86f, -13); c.shape("M-21 0Q-15 -31 11 -31Q31 -29 34 -7Q24 -17 17 -12L20 0Z", 0xD42F36FF); c.fill({-24, -5, 47, 11}, 5.5f, 0xFFFFFFFF); c.circle({34, -4}, 6.5f, 0xFFFFFFFF); c.pop();
}
void draw_cap(Canvas& c, RectF q, float down, int seed) {
  if (q.w < 60) return; Dice r{seed * 77 + 1}; r(); float X = q.x + 4, Y = q.y, w = q.w - 8, in = w - 60, b = std::min(4.f, down * .5f); auto d = format("M{} {}Q{} {} {} {}", X + 8, Y + b, X + 4, Y - 11, X + 30, Y - 10); int n = std::max(1, int(std::lround(w / 95)));
  for (int k = 0; k < n; ++k) { float a = X + 30 + in * (k + 1) / n; d += format("Q{} {} {} {}", a - in / n / 2, Y - 15 - r() * 8, a, Y - 10); } d += format("Q{} {} {} {}", X + w - 4, Y - 11, X + w - 8, Y + b); int m = std::max(3, int(std::lround(w / 44)));
  for (int k = 0; k < m; ++k) { float a = X + w - 8 - (w - 16) * (k + 1) / m; d += format("Q{} {} {} {}", a + (w - 16) / m / 2, Y + b + 2 * (down - b - 1) * (.35f + r() * .65f), a, Y + b); } d += 'Z'; c.shape(d, 0xFFFFFFFF, 0xC9DCF4FF, 1.2f);  // la mijloc, arcul coboară pe jumătate
}
void draw_flake(Canvas& c, Pt p, float s, float deg) {
  c.push(p, s, deg); std::string d; for (int k = 0; k < 6; ++k) { float a = k * 1.0471976f; auto q = [&](float x, float y) { return format("{} {}", x * std::cos(a) - y * std::sin(a), x * std::sin(a) + y * std::cos(a)); }; d += "M0 0L" + q(0, -1) + "M" + q(0, -.55f) + "L" + q(.3f, -.81f) + "M" + q(0, -.55f) + "L" + q(-.3f, -.81f); } c.shape(d, 0, 0xFFFFFFF0, .17f); c.pop();
}
