// SPDX-License-Identifier: GPL-3.0-only
#include "app/sign.h"
#include "core/settings.h"
#include "ui/palette.h"
#include "app/christmas.h"
#include "app/glass.h"
#include "core/app_name.h"
#include "ui/canvas.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <windows.h>
namespace {
enum class Ink { Glass, Gold, Neon, Soft, Leaf, Candy, Game };
struct NameLook { const char* id; Ink kind; const wchar_t* font; int bold, thin; float size; bool caps; uint32_t a, b, c; int x = 36; };  // bold: „Glyco”, thin: „Glass”; culori 0xRRGGBB
const NameLook kLooks[] = {
  {"curent", Ink::Glass, L"Segoe UI Variable Display", 750, 430, 56, false, 0xFFFFFF, 0xBFF7EE, 0x04121F}, {"amurg", Ink::Glass, L"Segoe UI Variable Display", 750, 430, 56, false, 0xFFFFFF, 0xFFF0E2, 0x1A0A1E},
  {"iarna", Ink::Gold, L"Segoe Script", 700, 700, 50, false, 0xFFF3C4, 0xF0BF4A, 0xA96F12}, {"matase", Ink::Gold, L"Constantia", 700, 400, 56, false, 0xFFF0CE, 0xE8B45A, 0x8E5A16},
  {"spatial", Ink::Glass, L"Segoe UI Variable Display", 750, 430, 52, false, 0xFFFFFF, 0xE6DCFF, 0x140A2C, 104}, {"cockpit", Ink::Neon, L"Bahnschrift", 600, 600, 44, true, 0xFF2BD6, 0x00F0FF, 0x010208},
  {"flori", Ink::Soft, L"Gabriola", 700, 700, 84, false, 0xE0457F, 0x8A5BE0, 0xFFFFFF}, {"jungla", Ink::Leaf, L"Georgia", 700, 700, 52, false, 0xD8FF8A, 0x2FA04A, 0x03170F},
  {"copii", Ink::Candy, L"Comic Sans MS", 700, 700, 52, false, 0xFF5C8A, 0x6A3FE0, 0x2B3A7A}, {"jucatori", Ink::Game, L"Bahnschrift", 700, 700, 46, true, 0xB6FF3B, 0xFF3CC8, 0x030408}};
using Mask = std::vector<float>;
void smooth(Mask& v, int w, int h, float radius) {  // trei medii la rând, ca un Gauss
  int r = std::max(1, int(radius + .5f)); Mask t(v.size()); float k = 1.f / float(2 * r + 1); for (int pass = 0; pass < 3; ++pass) {
    for (int y = 0; y < h; ++y) { float s = 0; auto at = [&](int x) { return x < 0 || x >= w ? 0.f : v[size_t(y) * w + x]; }; for (int x = -r; x <= r; ++x) s += at(x); for (int x = 0; x < w; ++x) { t[size_t(y) * w + x] = s * k; s += at(x + r + 1) - at(x - r); } }
    for (int x = 0; x < w; ++x) { float s = 0; auto at = [&](int y) { return y < 0 || y >= h ? 0.f : t[size_t(y) * w + x]; }; for (int y = -r; y <= r; ++y) s += at(y); for (int y = 0; y < h; ++y) { v[size_t(y) * w + x] = s * k; s += at(y + r + 1) - at(y - r); } } }
}
struct C3 { float v[3]; }; C3 of(uint32_t c) { return {{float(c & 255), float(c >> 8 & 255), float(c >> 16 & 255)}}; } C3 ink(uint32_t c) { return of(toned_rgb(c)); } C3 mix(C3 a, C3 b, float k) { for (int i = 0; i < 3; ++i) a.v[i] += (b.v[i] - a.v[i]) * k; return a; }
}
void draw_mark(Canvas& c, Pt m, float k, uint32_t letter) { c.push(m, k); c.shape("M-10 -36H-16Q-36 -36 -36 -15V15Q-36 36 -15 36H15Q36 36 36 15V9H-2", 0, letter, 15); using P = std::pair<float, uint32_t>; const P orb[] = {{0.f, 0xFFD06AFF}, {.55f, 0xFF8A55FF}, {1.f, 0xF2487AFF}}; c.shape("M15 -37.5C25.49 -37.5 34 -28.99 34 -18.5C34 -8.01 25.49 0.5 15 0.5C4.51 0.5 -4 -8.01 -4 -18.5C-4 -28.99 4.51 -37.5 15 -37.5Z", orb, -37.5f, .5f); c.circle({9, -25}, 5.5f, 0xFFF3D0B0); c.pop(); }
void draw_logo(Canvas& c, RectF r) {
  float k = r.w / 120, q = 28 * k, s = q * .5523f, x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h; auto d = std::format("M{0} {2}H{1}C{3} {2} {4} {5} {4} {6}V{7}C{4} {8} {3} {9} {1} {9}H{0}C{10} {9} {11} {8} {11} {7}V{6}C{11} {5} {10} {2} {0} {2}Z", x0 + q, x1 - q, y0, x1 - q + s, x1, y0 + q - s, y0 + q, y1 - q, y1 - q + s, y1, x0 + q - s, x0);
  using P = std::pair<float, uint32_t>; const P bg[] = {{0.f, 0x3148A6FF}, {1.f, 0x1A1040FF}}; c.shape(d, bg, y0, y1); c.shape(d, 0, 0xFFFFFF50, std::max(1.f, 1.6f * k)); draw_mark(c, {r.x + r.w / 2, r.y + r.h / 2}, k * .94f, 0x7AA6FFFF);
}
void write_name(std::vector<uint32_t>& px, int W, int H, const std::string& id) {
  const float s = H / 960.f; if (s < .3f || W < 640 * s) return; const NameLook* L = &kLooks[0]; for (auto& x : kLooks) if (id == x.id) L = &x; const int X = int(L->x * s), Y = int(34 * s), w = int(560 * s), h = int(150 * s); constexpr float tx = 26, ty = 22;
  std::wstring all = kAppName, one = all.substr(0, 5), two = all.substr(5); if (L->caps) { CharUpperW(one.data()); CharUpperW(two.data()); auto wide = [](std::wstring q) { std::wstring r; for (wchar_t c : q) { r += c; r += L'\u2009'; } return r; }; one = wide(one); two = wide(two); }
  Mask M(size_t(w) * h); float end = 0, base = 0; std::vector<float> stops; { Canvas c(w, h, s, L->font); TextStyle a{L->size, 0xFFFFFFFF, L->bold}, b{L->size, 0xFFFFFFFF, L->thin}; float t = c.measure(one, a), room = 104; end = tx + t + c.measure(two, b); c.text(one, {tx, ty - 8, t + 20, room}, a); c.text(two, {tx + t, ty - 8, 520 - t, room}, b); base = ty - 8 + room / 2; if (L->kind == Ink::Candy) for (size_t i = 1; i <= all.size(); ++i) stops.push_back((tx + c.measure(all.substr(0, i), a)) * s); auto v = c.pixels(); for (size_t i = 0; i < v.size(); ++i) M[i] = (v[i] >> 24) / 255.f; }
  std::vector<uint32_t> back(size_t(w) * h), soft; for (int y = 0; y < h; ++y) std::copy_n(px.begin() + ptrdiff_t(Y + y) * W + X, w, back.begin() + ptrdiff_t(y) * w); soft = back; soften(soft, w, h, std::max(2, int(7 * s)));
  Mask edge = M, fat = M, glow; smooth(edge, w, h, .9f * s); smooth(fat, w, h, 1.5f * s); auto at = [&](const Mask& m, int x, int y) { return x < 0 || y < 0 || x >= w || y >= h ? 0.f : m[size_t(y) * w + x]; };
  if (L->kind == Ink::Neon) { glow.resize(M.size()); for (size_t i = 0; i < M.size(); ++i) glow[i] = std::clamp((1 - std::fabs(2 * edge[i] - 1)) * 1.5f, 0.f, 1.f); fat = glow; smooth(glow, w, h, 6 * s); } else { glow.assign(M.size(), 0); int dy = int(3 * s); for (int y = dy; y < h; ++y) for (int x = 0; x < w; ++x) glow[size_t(y) * w + x] = M[size_t(y - dy) * w + x]; smooth(glow, w, h, 4.5f * s); }
  const float top = (base - L->size * .42f) * s, low = (base + L->size * .46f) * s, right = end * s; const C3 ca = ink(L->a), cb = ink(L->b), cc = ink(L->c), white = ink(0xFFFFFF);
  for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) {
    size_t i = size_t(y) * w + x; C3 c = of(back[i]); float m = M[i], g = glow[i], ky = std::clamp((y - top) / (low - top), 0.f, 1.f), kx = std::clamp((x - tx * s) / (right - tx * s), 0.f, 1.f); int d = std::max(1, int(1.1f * s)); float nx = at(edge, x + d, y) - at(edge, x - d, y), ny = at(edge, x, y + d) - at(edge, x, y - d), lit = std::clamp((nx * .55f + ny * .84f) * 1.5f, 0.f, 1.f), dark = std::clamp(-(nx * .55f + ny * .84f) * 1.3f, 0.f, 1.f);
    switch (L->kind) {
      case Ink::Glass: { c = mix(c, cc, std::min(.62f, g * .85f) * (1 - m)); C3 in = mix(mix(of(soft[i]), cb, .66f - .20f * ky), white, .16f); in = mix(in, white, std::min(1.f, lit * 1.05f)); in = mix(in, cc, dark * .22f); c = mix(c, in, m); break; }
      case Ink::Gold: { c = mix(c, ink(0x050912), std::min(.6f, g * .7f) * (1 - m)); C3 in = ky < .5f ? mix(ca, cb, ky * 2) : mix(cb, cc, ky * 2 - 1); in = mix(in, white, lit * .75f); in = mix(in, ink(0x4A2A04), dark * .45f); if (std::string(L->id) == "iarna") { float t = (3.1f + .9f * std::sin(x / s * .21f) + .6f * std::sin(x / s * .53f + 1)) * s; if (m > .3f && at(M, x, int(y - t)) < .45f) in = mix(ink(0xF4FAFF), ink(0xC9DDF6), std::clamp(ky * .5f + dark, 0.f, 1.f)); } c = mix(c, in, m); break; }
      case Ink::Neon: { C3 col = mix(ca, cb, kx); c = mix(c, cc, std::min(.5f, g)); c = mix(c, col, std::min(.78f, g * 1.7f)); c = mix(c, col, m * .10f); float r = fat[i]; c = mix(c, mix(col, white, std::max(0.f, r - .55f) * 1.1f), r); break; }
      case Ink::Soft: { c = mix(c, ink(0xB0507F), std::min(.30f, g * .34f) * (1 - m)); c = mix(c, white, std::clamp(at(fat, x, y) * 2.6f, 0.f, 1.f)); C3 in = mix(ca, cb, kx); in = mix(in, white, lit * .30f); c = mix(c, in, m); break; }
      case Ink::Leaf: { c = mix(c, cc, std::min(.65f, g * .8f) * (1 - m)); C3 in = mix(ca, cb, std::pow(ky, .8f)); float vein = std::fabs(std::fmod((x + y * .9f) / s, 11.f) - 5.5f); if (vein < .7f) in = mix(in, ink(0xF4FFD0), .28f); in = mix(in, white, lit * .5f); in = mix(in, cc, dark * .4f); c = mix(c, in, m); break; }
      case Ink::Candy: { static const uint32_t col[] = {0x1E8BE8, 0xFF7A2F, 0x12A5A0, 0xE0A100}; size_t k = 0; while (k + 1 < stops.size() && float(x) > stops[k]) ++k; c = mix(c, cc, std::min(.34f, g * .42f) * (1 - m)); c = mix(c, white, std::clamp(at(fat, x, y) * 3.2f, 0.f, 1.f)); C3 in = mix(mix(ink(col[k % 4]), white, .24f * (1 - ky)), white, lit * .45f); c = mix(c, in, m); break; }
      case Ink::Game: { int d2 = int(2.4f * s); bool slit = ky > .52f && ky < .64f; int j = slit ? int(4 * s) : 0; float a = at(M, x - d2 - j, y), b = at(M, x + d2 - j, y), q = at(M, x - j, y); c = mix(c, cc, std::min(.72f, g)); c = mix(c, ca, a * .95f); c = mix(c, cb, b * .95f); c = mix(c, mix(white, ink(0xC9D2E6), ky), q); break; } }
    uint32_t o = 0xFF000000; for (int k = 0; k < 3; ++k) o |= uint32_t(std::clamp(c.v[k] + .5f, 0.f, 255.f)) << k * 8; back[i] = o; }
  Canvas c(w, h, s, L->font, back.data()); float ex = end + 10, my = base;  // un mic semn la sfârșit, potrivit cu tema
  if (id == "iarna") { draw_flake(c, {ex + 14, my - 14}, 13, 12); c.circle({ex + 32, my + 6}, 2.2f, 0xFFFFFFE0); c.circle({ex + 2, my + 10}, 1.6f, 0xFFFFFFC0); }
  else if (L->kind == Ink::Neon) { float y = my + 33, n = end - tx; c.line({tx, y}, {tx + n * .30f, y}, L->a << 8 | 255, 2.4f); c.line({tx + n * .34f, y}, {tx + n * .82f, y}, L->a << 8 | 90, 1.2f); c.line({tx + n * .86f, y}, {tx + n, y}, L->b << 8 | 255, 2.4f); }
  else if (id == "flori") { static const uint32_t col[] = {0xFF9CC2FF, 0xC9B0FFFF}; for (int f = 0; f < 2; ++f) { Pt m{ex + 8 + f * 25.f, my - 9 + f * 17.f}; float k = f ? .62f : .95f; for (int p = 0; p < 6; ++p) { c.push(m, k, p * 60.f + f * 20); c.shape("M0 0C-9 -7 -7 -19 0 -21C7 -19 9 -7 0 0Z", col[f]); c.pop(); } c.circle(m, 5 * k, 0xFFD36AFF); } }
  else if (id == "jungla") for (int f = 0; f < 3; ++f) { static const uint32_t col[] = {0x7FD65AFF, 0x2FA04AFF, 0xB6EF6AFF}; c.push({ex + 2, my + 8}, .9f - f * .13f, -8 + f * 38.f); c.shape("M0 0C-11 -9 -10 -30 0 -42C10 -30 11 -9 0 0Z", col[f]); c.shape("M0 0V-37M0 -10L-5 -16M0 -10L5 -16M0 -20L-5 -26M0 -20L5 -26", 0, 0xEFFFC070, 1); c.pop(); }
  else if (id == "copii") { for (int f = 0; f < 2; ++f) { c.push({ex + 16 + f * 24.f, my - 12 + f * 15.f}, f ? .85f : 1.45f, f ? 14.f : -12.f); c.shape("M0 -11L3.2 -3.8L11 -3.2L5 1.9L7 9.5L0 5.3L-7 9.5L-5 1.9L-11 -3.2L-3.2 -3.8Z", f ? 0xFF7FA6FF : 0xFFC93AFF, 0xFFFFFFFF, 1.8f); c.pop(); } }
  else if (id == "jucatori") { float y = my + 32, n = end - tx; for (int i = 0; i < 18; ++i) { c.push({tx + n * float(i) / 18, y}); c.shape("M4 0H13L9 6H0Z", i < 13 ? L->a << 8 | 255 : L->b << 8 | 255); c.pop(); } c.push({ex + 12, my + 2}, 1.15f); c.shape("M4 -18L-9 3H-1L-4 18L10 -5H2Z", L->a << 8 | 255, 0x030408FF, 1.4f); c.pop(); }
  else if (L->kind == Ink::Glass) { Pt m{ex + 19, my + 2}; c.glow(m, 26, with_alpha(L->b << 8 | 255, .30f)); draw_mark(c, m, .40f, L->b << 8 | 255); }
  auto v = c.pixels(); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) px[size_t(Y + y) * W + X + x] = v[size_t(y) * w + x] | 0xFF000000;
}
RectF name_place(float h) { float k = h / 960; return {60 * k, 72 * k, 410 * k, 62 * k}; }
bool name_fits(const std::string& id, Therapy t, RectI a) {
  auto n = name_place(float(a.h)); for (auto& w : make_layout(layout_key(find_theme(id)), t, a)) if (w.id != "hud" && n.x < float(w.rc.x + w.rc.w) && float(w.rc.x) < n.x + n.w && n.y < float(w.rc.y + w.rc.h) && float(w.rc.y) < n.y + n.h) return false; return true; }
