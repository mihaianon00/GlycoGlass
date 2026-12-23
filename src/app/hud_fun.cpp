// SPDX-License-Identifier: GPL-3.0-only
#include "app/hud_fun.h"
#include "core/strings_ro.h"
#include <algorithm>
#include <cmath>
#include <format>
using P = std::pair<float, uint32_t>; static constexpr float kRad = .0174532925f; static Pt at_(Pt m, float deg, float r) { return {m.x + r * std::sin(deg * kRad), m.y - r * std::cos(deg * kRad)}; }
static uint32_t mix(uint32_t a, uint32_t b, float k) { uint32_t r = 0; for (int s = 0; s < 32; s += 8) r |= uint32_t(float(a >> s & 255) + (float(b >> s & 255) - float(a >> s & 255)) * k + .5f) << s; return r; }
uint32_t kid_color(int i) { static const uint32_t v[] = {0x7C6BF2FF, 0xFF6F91FF, 0x35A7FFFF, 0x2FBF83FF, 0xFFA63DFF, 0xF25C9CFF, 0x9A5CF0FF, 0x20B9C4FF}; return v[unsigned(i) % 8]; }
uint32_t game_color(int i) { static const uint32_t v[] = {0xB6FF3BFF, 0xFF3CC8FF, 0x38C6FFFF, 0xFFB02EFF, 0xFFE23AFF, 0xFF8A4AFF, 0xA36BFFFF, 0x4DFFA0FF}; return v[unsigned(i) % 8]; }
void draw_ears(Canvas& c, Pt m, float r, int kind, uint32_t col, uint32_t in, float w) {
  for (float s : {-1.f, 1.f}) switch (kind & 3) {
    case 0: { Pt p = at_(m, s * (44 + w), r * .96f); c.circle(p, r * .36f, col); c.circle(p, r * .19f, in); break; }
    case 1: { c.push(at_(m, s * (36 + w * .5f), r * .72f), r, s * (30 + w)); c.shape("M-.40 .10C-.34 -.30 -.16 -.62 0 -.70C.16 -.62 .34 -.30 .40 .10Z", col); c.shape("M-.20 .04C-.16 -.20 -.08 -.38 0 -.44C.08 -.38 .16 -.20 .20 .04Z", in); c.pop(); break; }
    case 2: { c.push(at_(m, s * (21 + w * .5f), r * .92f), 1, s * (14 + w)); c.ellipse({0, -r * .34f}, r * .23f, r * .56f, col); c.ellipse({0, -r * .34f}, r * .11f, r * .40f, in); c.pop(); break; }
    default: { Pt p = at_(m, s * (54 + w), r * 1.02f); c.circle(p, r * .45f, col); c.circle(p, r * .27f, in); } }
}
Mood mood_of(const Glance& g, const Snapshot& s, const Settings& set, bool hidden) { if (g.none || g.struck || hidden || s.last24h.empty()) return Mood::Asleep; int v = s.last24h.back().mgdl; return v >= set.target_lo && v <= set.target_hi ? Mood::Happy : Mood::Awake; }
void draw_drop(Canvas& c, Pt m, float k, Mood d) {
  c.push(m, k); const P body[] = {{0.f, 0x7FD6FFFF}, {.55f, 0x2F9DF4FF}, {1.f, 0x1668D8FF}}; constexpr uint32_t dark = 0x15306BFF; for (float s : {-1.f, 1.f}) c.shape(d == Mood::Happy ? std::format("M{} 8Q{} 0 {} -14", s * 22, s * 34, s * 36) : std::format("M{} 10Q{} 16 {} 24", s * 22, s * 32, s * 33), 0, 0x1F7FE4FF, 6); c.shape("M0 -40C9 -19 27 -6 27 13C27 29 15 38 0 38C-15 38 -27 29 -27 13C-27 -6 -9 -19 0 -40Z", body, -40, 38); c.push({-11, -8}, 1, 24); c.ellipse({0, 0}, 4.2f, 8.5f, 0xFFFFFF80); c.pop();
  for (float s : {-1.f, 1.f}) { Pt e{s * 9.5f, 9}; if (d == Mood::Asleep) { c.push(e); c.shape("M-5 0Q0 5 5 0", 0, dark, 2.4f); c.pop(); } else { c.circle(e, 6.4f, 0xFFFFFFFF); c.circle({e.x, e.y + .6f}, 4.1f, dark); c.circle({e.x - 1.5f, e.y - 1.4f}, 1.6f, 0xFFFFFFFF); } c.ellipse({s * 17.5f, 18}, 4, 2.7f, 0xFF8FB0D0); }
  if (d == Mood::Happy) c.shape("M-7.500 18.500Q0 29 7.500 18.500Z", 0xFFFFFFFF, dark, 1.8f); else if (d == Mood::Awake) c.ellipse({0, 22}, 3.2f, 3.8f, dark); else { c.shape("M-3 22H3", 0, dark, 2.2f); c.shape("M30 -20H38L30 -11H38M42 -34H48L42 -27H48", 0, 0x6A7AB8FF, 2.2f); } c.pop();
}
void kids_ornament(Canvas& c) {  // nor rotund, inele de apă, de la albastru la turcoaz deschis, și steluțe
  Pt o{0, 0}; const P h[] = {{0.f, 0xFFFFFFE0}, {.7f, 0xFFFFFF60}, {1.f, 0xFFFFFF00}}; c.ball(o, 304, h); for (int i = 0; i < 20; ++i) { Pt p = at_(o, i * 18.f, 246); c.circle({p.x, p.y + 4}, 40, 0xC9DFF8FF); } for (int i = 0; i < 20; ++i) c.circle(at_(o, i * 18.f, 244), i % 2 ? 41.f : 36.f, 0xFFFFFFFF); static const uint32_t bow[] = {0x1B87CFFF, 0x2FA3E3FF, 0x4FBCEFFF, 0x7AD3F5FF, 0xA9E5F8FF, 0xD8F4FCFF}; for (int i = 0; i < 6; ++i) c.ring(o, 240 - i * 7.6f, bow[i], 8.2f);
  for (int i = 0; i < 10; ++i) { Pt p = at_(o, i * 36.f + 18, 266); c.push(p, i % 2 ? .82f : 1.1f, i * 36.f + 18); if (i % 2) c.shape("M0 5.5C-8 -1 -7.500 -9 -3 -9C-1 -9 0 -7 0 -6C0 -7 1 -9 3 -9C7.500 -9 8 -1 0 5.5Z", 0xFF7FA6FF); else c.shape("M0 -11L3.2 -3.8L11 -3.2L5 1.900L7 9.500L0 5.300L-7 9.500L-5 1.900L-11 -3.200L-3.200 -3.800Z", 0xFFC93AFF); c.pop(); }
}
void kids_button(Canvas& c, Pt m, float r, size_t slot, uint32_t mark, float part, float turn, bool hot) {
  uint32_t col = kid_color(int(slot)); float w = hot ? 5 * std::sin(turn * kRad * 5) : 0; const P sh[] = {{0.f, 0x2B3A7A58}, {.72f, 0x2B3A7A58}, {1.f, 0x2B3A7A00}}; c.ball({m.x, m.y + 7}, r * 1.24f, sh); draw_ears(c, m, r, int(slot), mix(col, 0x20205AFF, .10f), mix(col, 0xFFFFFFFF, .62f), w); if (hot) c.glow(m, 88, with_alpha(col, .5f));
  const P v[] = {{0.f, mix(col, 0xFFFFFFFF, .42f)}, {.6f, col}, {1.f, mix(col, 0x20205AFF, .20f)}}; c.ball(m, r, v, {-.2f, -.45f}, 1.5f); c.push({m.x - r * .34f, m.y - r * .54f}, 1, -30); c.ellipse({0, 0}, r * .27f, r * .13f, 0xFFFFFF90); c.pop(); for (float s : {-1.f, 1.f}) c.ellipse({m.x + s * r * .62f, m.y + r * .38f}, r * .15f, r * .10f, 0xFF9EBE80);
  c.ring(m, r + 3.4f, 0xFFFFFFFF, 6.4f); if (part > 0) c.arc(m, r + 3.4f, 0, part, mark, 4);
}
std::string chamfer(float x, float y, float w, float h, float k) { return std::format("M{:.2f} {:.2f}H{:.2f}L{:.2f} {:.2f}V{:.2f}L{:.2f} {:.2f}H{:.2f}L{:.2f} {:.2f}V{:.2f}Z", x + k, y, x + w - k, x + w, y + k, y + h - k, x + w - k, y + h, x + k, x, y + h - k, y + k); }
static std::string octagon(Pt m, float r) { std::string s; for (int i = 0; i < 8; ++i) { Pt p = at_(m, 22.5f + i * 45.f, r); s += std::format("{}{:.2f} {:.2f}", i ? "L" : "M", p.x, p.y); } return s + "Z"; }
void game_ornament(Canvas& c) {
  Pt o{0, 0}; const P h[] = {{.45f, 0xB6FF3B30}, {.75f, 0xFF3CC828}, {1.f, 0xFF3CC800}}; c.ball(o, 300, h); for (int i = 0; i < 72; ++i) { float a = i * 5.f; bool big = i % 6 == 0; c.line(at_(o, a, 210), at_(o, a, big ? 226.f : 218.f), big ? 0xB6FF3BE0 : 0xFFFFFF40, big ? 3.f : 1.6f); }
  for (int q = 0; q < 4; ++q) { float a = q * 90.f + 20; uint32_t k = q % 2 ? 0xFF3CC8FF : 0xB6FF3BFF; c.arc(o, 248, a / 360, 50.f / 360, with_alpha(k, .20f), 22); for (int i = 0; i < 5; ++i) c.arc(o, 248, (a + i * 10.f + .8f) / 360, 8.4f / 360, k, 11); c.arc(o, 268, (a - 14) / 360, 78.f / 360, with_alpha(k, .55f), 1.6f); c.push(at_(o, a + 70, 250), 1, a + 70); c.shape("M-9 -7L0 8L9 -7Z", 0xFFFFFFD0); c.pop(); } c.ring(o, 282, 0xFFFFFF24, 1);
}
void game_button(Canvas& c, Pt m, float r, uint32_t col, float part, float turn, bool hot) {
  const P sh[] = {{0.f, 0x000000B0}, {.7f, 0x000000B0}, {1.f, 0x00000000}}; c.ball({m.x, m.y + 5}, r * 1.35f, sh); if (hot) c.glow(m, 96, with_alpha(col, .55f)); const P v[] = {{0.f, 0x272B39FF}, {.5f, 0x141722FF}, {1.f, 0x0A0B11FF}}; auto o = octagon(m, r); c.shape(o, v, m.y - r, m.y + r); c.glow({m.x, m.y + r * .62f}, r * .95f, with_alpha(col, hot ? .60f : .38f)); c.shape(octagon(m, r - 5), 0, 0xFFFFFF18, 1.2f); c.shape(o, 0, with_alpha(col, .25f), 6); c.shape(o, 0, col, 2);
  float k = hot ? std::fmod(turn / 45, 8.f) : 0; for (int i = 0; i < 8; ++i) { float a = 22.5f + float(i) * 45; Pt p = at_(m, a, r + 10), q = at_(m, a + 45, r + 10); auto cut = [&](float t) { return Pt{p.x + (q.x - p.x) * t, p.y + (q.y - p.y) * t}; }; bool on = (float(i) + .5f) / 8 < part; c.line(cut(.12f), cut(.88f), on ? hot && int(k) == i ? 0xFFFFFFFF : col : 0xFFFFFF26, 3.6f); }  // opt segmente, ca un scut
}
void game_core(Canvas& c, Pt m, const Theme& t, float ring) {
  const P sh[] = {{0.f, 0x000000A0}, {.8f, 0x000000A0}, {1.f, 0x00000000}}; c.ball({m.x, m.y + 8}, 236, sh); const P v[] = {{0.f, 0x1A1E2AF8}, {.72f, 0x0C0E15FA}, {1.f, 0x05060AFC}}; c.ball(m, 196, v); for (int i = 0; i < 6; ++i) { float w = 120 - std::fabs(float(i) - 2.5f) * 22; c.line({m.x - w, m.y - 60 + i * 24.f}, {m.x + w, m.y - 60 + i * 24.f}, 0xFFFFFF07, 1); } c.ring(m, 197, with_alpha(t.accent, .20f), 9); c.ring(m, 197, t.accent, 2); c.ring(m, ring - 14, 0xFFFFFF16, 1);
  for (float a : {45.f, 135.f, 225.f, 315.f}) { c.push(at_(m, a, 197), 1, a); c.fill({-13, -5, 26, 10}, 2, 0x0B0C12FF); c.fill({-10, -2, 20, 4}, 1, t.second); c.pop(); }
}
void draw_level(Canvas& c, Pt m, const Theme& t, int p) { constexpr int n = 14; float w = 9, g = 2.4f, x = m.x - (n * w + (n - 1) * g) / 2; c.text(p < 0 ? std::wstring(ro::kLevelNone) : std::format(L"{} {}%", ro::kLevelWord, p), {m.x - 90, m.y - 22, 180, 18}, {12, with_alpha(t.ink, .88f), 750, Align::Center}); for (int i = 0; i < n; ++i) { bool on = p >= 0 && i < int(p * n / 100.f + .5f); c.push({x + i * (w + g), m.y}); c.shape("M2.500 0H9L6.500 8H0Z", on ? mix(t.second, t.accent, float(i) / (n - 1)) : 0xFFFFFF26); c.pop(); } }
