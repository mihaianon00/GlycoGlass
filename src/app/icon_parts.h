// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/icon_tile.h"
#include "ui/canvas.h"
#include <algorithm>
#include <cmath>
#include <vector>
// Uneltele comune ale seturilor de iconițe.
inline std::vector<float> alpha_of(Canvas& c) { auto v = c.pixels(); std::vector<float> r(v.size()); for (size_t i = 0; i < v.size(); ++i) r[i] = (v[i] >> 24) / 255.f; return r; }
// Desenul unui program desprins de culoarea lui de fond: cât de mult se deosebește fiecare punct de ea.
inline float apart(uint32_t q, uint32_t g) { int d = 0; for (int b = 0; b < 24; b += 8) d = std::max(d, std::abs(int(q >> b & 255) - int(g >> b & 255))); return std::clamp((d - 16) / 64.f, 0.f, 1.f); }
inline uint32_t mix(uint32_t a, uint32_t b, float k) { uint32_t r = 0; for (int s = 0; s < 32; s += 8) r |= uint32_t(float(a >> s & 255) + (float(b >> s & 255) - float(a >> s & 255)) * k + .5f) << s; return r; }
inline uint32_t rgba(uint32_t argb) { return argb << 8 | 255; }
inline std::vector<uint32_t> placed(const Picture& p, const IconLook& l, int px, Pt m, float side) { float k = side / float(std::max(l.box.w, l.box.h)); Canvas c(px, px, px / 120.f, L"Segoe UI"); c.picture(p.px.data(), p.w, p.h, {m.x - (l.box.x + l.box.w / 2.f) * k, m.y - (l.box.y + l.box.h / 2.f) * k, p.w * k, p.h * k}); return c.pixels(); }
inline std::vector<uint32_t> drawn(const char* path, int px, Pt m, float size, uint32_t ink) { Canvas c(px, px, px / 120.f, L"Segoe UI"); c.push({m.x - size / 2, m.y - size / 2}, size / 24); c.shape(path, with_alpha(ink, .20f), ink, 1.9f); c.pop(); return c.pixels(); }
inline uint32_t over(uint32_t top, uint32_t under, float a = 1) { float q = (top >> 24) / 255.f * a; uint32_t r = 0; for (int b = 0; b < 32; b += 8) r |= uint32_t(std::min(255.f, float(top >> b & 255) * a + float(under >> b & 255) * (1 - q) + .5f)) << b; return r; }
// Culoarea care îl deosebește pe un program de celelalte: fondul lui sau cea mai vie culoare din desen; dacă e cenușiu, una din paletă.
uint32_t lively(const Picture&, const IconLook&, uint32_t (*palette)(int));
Picture fun_icon(int kind, const Picture* p, const IconLook&, const char* sign, uint32_t color, int seed, int px);  // kind: 0 animăluț, 1 cub, 2 bomboană, 3 led, 4 pixeli, 5 arcade; p gol: un semn de-al nostru
