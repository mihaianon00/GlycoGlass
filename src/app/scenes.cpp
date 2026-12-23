// SPDX-License-Identifier: GPL-3.0-only
#include "app/scenes.h"
#include "app/play_pieces.h"
#include <algorithm>
#include <cmath>
#include <format>
namespace {
using P = std::pair<float, uint32_t>;
struct Dice { uint32_t q; float operator()() { q = uint32_t(uint64_t(q) * 48271 % 2147483647); return float(q) / 2147483647.f; } float in(float a, float b) { return a + (b - a) * (*this)(); } };
std::vector<uint32_t> finish(Canvas& c) { auto v = c.pixels(); for (auto& p : v) p |= 0xFF000000; return v; }
struct Fit { float k, x, y; }; Fit cover(const Canvas& c) { float k = std::max(c.w() / 1536, c.h() / 960); return {k, (c.w() - 1536 * k) / 2, c.h() - 960 * k}; }
void cloud(Canvas& c, float x, float y, float s, float a) { c.push({x, y}, s); uint32_t low = with_alpha(0xCFE6FBFF, a), top = with_alpha(0xFFFFFFFF, a); for (auto [px, py, r] : {std::tuple{-46.f, 6.f, 24.f}, {-16.f, -10.f, 34.f}, {24.f, -4.f, 30.f}, {52.f, 8.f, 21.f}}) c.circle({px, py + 5}, r, low); c.fill({-68, 4, 140, 30}, 15, low); for (auto [px, py, r] : {std::tuple{-46.f, 6.f, 24.f}, {-16.f, -10.f, 34.f}, {24.f, -4.f, 30.f}, {52.f, 8.f, 21.f}}) c.circle({px, py}, r, top); c.fill({-68, 0, 140, 28}, 14, top); c.pop(); }
void airship(Canvas& c, float x, float y, float s, uint32_t a, uint32_t b) {  // balon cu coș
  c.push({x, y}, s); const P body[] = {{0.f, a}, {1.f, a}}; c.shape("M0 -78C46 -78 74 -46 74 -6C74 34 38 60 20 84H-20C-38 60 -74 34 -74 -6C-74 -46 -46 -78 0 -78Z", body, -78, 84); c.shape("M0 -78C22 -78 36 -46 36 -6C36 34 18 60 10 84H-10C-18 60 -36 34 -36 -6C-36 -46 -22 -78 0 -78Z", b); c.shape("M0 -78C8 -78 13 -46 13 -6C13 34 7 60 4 84H-4C-7 60 -13 34 -13 -6C-13 -46 -8 -78 0 -78Z", a); c.push({-34, -40}, 1, -28); c.ellipse({0, 0}, 9, 20, 0xFFFFFF70); c.pop();
  c.line({-18, 84}, {-13, 108}, 0x7A5230FF, 2); c.line({18, 84}, {13, 108}, 0x7A5230FF, 2); c.fill({-16, 106, 32, 22}, 6, 0xB97A45FF); c.fill({-18, 104, 36, 7}, 3.5f, 0x8A5730FF); c.pop();
}
void frond(Canvas& c, float x, float y, float L, float deg, uint32_t col) { c.push({x, y}, L / 100, deg + 90); c.shape("M0 0C-24 -20 -22 -66 0 -100C22 -66 24 -20 0 0Z", col); c.shape("M0 -4V-90", 0, 0xFFFFFF48, 2); c.pop(); }
void palm(Canvas& c, float x, float y, float s, float lean) {
  c.push({x, y}, s); c.shape(std::format("M-14 0Q{} -150 {} -290L{} -286Q{} -150 22 0Z", lean * 30, lean * 62, lean * 62 + 22, lean * 30 + 34), 0xA9713FFF); for (int i = 1; i < 6; ++i) { float k = i / 6.f; c.line({lean * 60 * k * k - 8 + k * 6, -290 * k}, {lean * 60 * k * k + 22 - k * 2, -290 * k + 4}, 0x8F5B3080, 3); } int n = 0; for (float a : {-200.f, -165.f, -130.f, -60.f, -25.f, 10.f, 35.f}) frond(c, lean * 62 + 10, -290, 170, a, n++ % 2 ? 0x2F9E58FF : 0x3FB765FF); c.circle({lean * 62 + 4, -276}, 13, 0x7A4A2BFF); c.circle({lean * 62 + 26, -270}, 13, 0x8C5A36FF); c.pop(); }
void lolly(Canvas& c, float x, float y, float s, uint32_t leaf, uint32_t light) { c.push({x, y}, s); c.fill({-5, -46, 10, 48}, 4, 0x9A6A42FF); c.circle({0, -74}, 36, leaf); c.circle({-10, -84}, 17, light); c.pop(); }  // copac rotund
}
std::vector<uint32_t> draw_sky(int W, int H) {
  Canvas c(W, H, H / 960.f, L"Segoe UI"); auto f = cover(c); c.push({f.x, f.y}, f.k); Dice d{417}; const P sky[] = {{0.f, 0x68BEFFFF}, {.50f, 0xB4E3FFFF}, {.80f, 0xFFF0D2FF}, {1.f, 0xFFE6C0FF}}; c.vertical({0, 0, 1536, 960}, sky);
  Pt sun{1392, 128}; c.glow(sun, 250, 0xFFF3B0C8); for (int i = 0; i < 12; ++i) { c.push(sun, 1, i * 30.f); c.shape("M-8 -72L0 -98L8 -72Z", 0xFFD35AFF); c.pop(); } c.circle(sun, 60, 0xFFDB63FF); c.circle({sun.x - 6, sun.y - 7}, 50, 0xFFE680FF); c.circle({sun.x - 18, sun.y - 6}, 5, 0x7A4A10FF); c.circle({sun.x + 18, sun.y - 6}, 5, 0x7A4A10FF); c.push(sun); c.shape("M-20 12Q0 32 20 12", 0, 0x7A4A10FF, 4); c.pop(); c.circle({sun.x - 32, sun.y + 10}, 7, 0xFF9E8AA0); c.circle({sun.x + 32, sun.y + 10}, 7, 0xFF9E8AA0);
  static const uint32_t bow[] = {0xFFFFFFFF, 0xE3F6FFFF, 0xBDE9FBFF, 0x93D9F5FF, 0x66C4EDFF, 0x3BA9E0FF}; for (int i = 0; i < 6; ++i) c.ring({768, 830}, 730 - i * 17.f, with_alpha(bow[i], .62f), 17.6f);
  for (auto [x, y, s, a] : {std::tuple{560.f, 62.f, .95f, .95f}, {1060.f, 92.f, .8f, .9f}, {470.f, 250.f, .5f, .7f}, {1225.f, 330.f, .62f, .8f}, {250.f, 640.f, .9f, .9f}, {1330.f, 640.f, 1.05f, .95f}, {40.f, 560.f, .8f, .8f}}) cloud(c, x, y, s, a);
  airship(c, 118, 330, 1.f, 0xFF6F91FF, 0xFFE27AFF); airship(c, 1424, 430, .78f, 0x7C6BF2FF, 0x7DE3F4FF); airship(c, 330, 505, .34f, 0x36C98FFF, 0xFFF3A0FF); airship(c, 1238, 214, .30f, 0xFFA94DFF, 0xFFFFFFFF);
  c.shape("M0 770Q260 640 640 742T1230 716T1536 724V960H0Z", 0xA8E58BFF); lolly(c, 466, 758, .62f, 0x4CB86BFF, 0x7FDB8EFF); lolly(c, 512, 756, .5f, 0xFF9AB8FF, 0xFFC3D5FF); lolly(c, 1268, 744, .75f, 0x4CB86BFF, 0x7FDB8EFF); lolly(c, 1338, 750, .95f, 0xFFB648FF, 0xFFD58AFF);
  palm(c, 392, 812, .92f, -1); palm(c, 1176, 806, .86f, 1); c.shape("M0 838Q380 748 820 826T1536 800V960H0Z", 0x7CD46AFF); c.shape("M0 900Q520 838 980 888T1536 872V960H0Z", 0x5DBF56FF); static const uint32_t petals[] = {0xFFFFFFFF, 0xFFD0E2FF, 0xFFF0A0FF, 0xD9C7FFFF}; for (int i = 0; i < 46; ++i) { float x = d.in(0, 1536), y = d.in(850, 950), r = 2.4f + (y - 850) * .022f; for (int k = 0; k < 5; ++k) { float a = k * 1.2566f; c.circle({x + std::cos(a) * r * 1.25f, y + std::sin(a) * r * 1.25f}, r * .82f, petals[i % 4]); } c.circle({x, y}, r * .75f, 0xFFC23AFF); }
  c.shape("M1222 -10Q1244 50 1236 94", 0, 0x3A8F4AFF, 7); frond(c, 1236, 22, 42, 12, 0x3FB765FF); frond(c, 1240, 58, 38, 158, 0x3FB765FF); draw_monkey(c, {1212, 150}, .56f, true);  // Momo pe liană
  int n = 0; for (auto [x, y, a] : {std::tuple{40.f, 962.f, -70.f}, {74.f, 972.f, -40.f}, {0.f, 934.f, -95.f}, {150.f, 988.f, -55.f}, {1500.f, 962.f, -110.f}, {1460.f, 976.f, -140.f}, {1536.f, 932.f, -88.f}, {1392.f, 988.f, -125.f}}) frond(c, x, y, 176, a, n++ % 2 ? 0x1F7F45FF : 0x2B9553FF);
  c.pop(); return finish(c);
}
std::vector<uint32_t> draw_arena(int W, int H) {
  Canvas c(W, H, H / 960.f, L"Segoe UI"); auto f = cover(c); c.push({f.x, f.y}, f.k); Dice d{2077}; const P sky[] = {{0.f, 0x05060AFF}, {.70f, 0x0C0E17FF}, {1.f, 0x07080CFF}}; c.vertical({0, 0, 1536, 960}, sky); c.glow({1420, 90}, 620, 0x9DFF2E30); c.glow({90, 780}, 640, 0xFF2EBC34); c.glow({768, 470}, 560, 0x4A5BFF16);
  constexpr float R = 30, dx = R * 1.7320508f, dy = R * 1.5f; auto hex = [](float x, float y, float r) { std::string s; for (int i = 0; i < 6; ++i) { float a = (60.f * float(i) - 30) * .0174533f; s += std::format("{}{:.1f} {:.1f}", i ? "L" : "M", x + r * std::cos(a), y + r * std::sin(a)); } return s + "Z"; };
  for (int j = 0; j * dy < 700; ++j) for (int i = 0; i * dx < 1580; ++i) { float x = i * dx + (j & 1 ? dx / 2 : 0), y = j * dy, far_ = std::hypot((x - 768) / 768, (y - 440) / 480); float a = std::clamp(far_ * .11f, .012f, .11f) * (y > 560 ? std::max(0.f, (700 - y) / 140) : 1.f); if (d() < .05f && far_ > .62f) c.shape(hex(x, y, R - 3), with_alpha(d() < .6f ? 0xB6FF3BFF : 0xFF3CC8FF, .05f + d() * .09f)); c.shape(hex(x, y, R - 2), 0, with_alpha(0xDDE6FFFF, a), 1); }
  for (auto [x, w, col, a] : {std::tuple{1170.f, 7.f, 0xB6FF3BFFu, .9f}, {1192.f, 26.f, 0xB6FF3BFFu, .16f}, {1236.f, 3.f, 0xFFFFFFFFu, .5f}, {1262.f, 12.f, 0xFF3CC8FFu, .75f}, {1292.f, 46.f, 0xFF3CC8FFu, .12f}}) { c.shape(std::format("M{} 0H{}L{} 210H{}Z", x + 210, x + 210 + w, x + w, x), with_alpha(col, a)); if (a > .7f) c.line({x + 210 + w / 2, 0}, {x + w / 2, 210}, with_alpha(col, .16f), w * 3.4f); }
  for (auto [x, w, col, a] : {std::tuple{40.f, 5.f, 0xFF3CC8FFu, .8f}, {60.f, 18.f, 0xFF3CC8FFu, .14f}, {100.f, 3.f, 0xB6FF3BFFu, .7f}}) c.shape(std::format("M{} 560H{}L{} 420H{}Z", x, x + w, x + 140 + w, x + 140), with_alpha(col, a * .7f));
  constexpr float hz = 690; const P floor_[] = {{0.f, 0x1A0A22FF}, {1.f, 0x07080CFF}}; c.vertical({0, hz, 1536, 960 - hz}, floor_); for (int i = -26; i <= 26; ++i) { float x = 768 + i * 24.f, X = 768 + i * 190.f; c.line({x, hz}, {X, 960}, with_alpha(i % 4 ? 0xFF3CC8FF : 0xB6FF3BFF, i % 4 ? .24f : .34f), 1.3f); } for (int i = 0; i < 12; ++i) { float t = float(i) / 11, y = hz + 270 * t * t; c.line({0, y}, {1536, y}, with_alpha(0xFF3CC8FF, .12f + t * .26f), 1 + t); } c.line({0, hz}, {1536, hz}, 0xFF3CC8C0, 1.6f); c.line({0, hz}, {1536, hz}, 0xFF3CC828, 9);
  for (int i = 0; i < 70; ++i) { float x = d.in(0, 1536), y = d.in(20, 680), z = d.in(1.2f, 3.6f); c.push({x, y}, 1, 45); c.fill({-z / 2, -z / 2, z, z}, 0, with_alpha(i % 3 ? 0xB6FF3BFF : 0xFF3CC8FF, d.in(.2f, .75f))); c.pop(); }
  c.pop(); return finish(c);
}
