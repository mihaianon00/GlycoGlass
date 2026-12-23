// SPDX-License-Identifier: GPL-3.0-only
#include "ui/palette.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <mutex>
#include <thread>
#include <unordered_map>
static std::atomic<uint32_t> g_now{34}; static std::mutex g_lock; static std::vector<uint32_t> g_keep; static thread_local int t_natural = 0;
Natural::Natural() { ++t_natural; } Natural::~Natural() { --t_natural; }
void use_palette(Palette p) { g_now = uint32_t(p.tone) << 16 | uint32_t(std::clamp(p.hue, 0, 359)); } Palette palette_now() { uint32_t v = g_now; return {Shade(v >> 16), int(v & 0xFFFF)}; }
void keep_colors(std::vector<uint32_t> v) { std::sort(v.begin(), v.end()); std::lock_guard l(g_lock); g_keep = std::move(v); }
static double lin(double c) { return c <= .04045 ? c / 12.92 : std::pow((c + .055) / 1.055, 2.4); }
double luminance_of(uint32_t c) { return .2126 * lin((c >> 16 & 255) / 255.) + .7152 * lin((c >> 8 & 255) / 255.) + .0722 * lin((c & 255) / 255.); }
static uint32_t from_hsl(double h, double s, double l) { double c = (1 - std::fabs(2 * l - 1)) * s, x = c * (1 - std::fabs(std::fmod(h / 60, 2) - 1)), m = l - c / 2, r = 0, g = 0, b = 0; int k = int(h / 60) % 6; (k == 0 ? (r = c, g = x) : k == 1 ? (r = x, g = c) : k == 2 ? (g = c, b = x) : k == 3 ? (g = x, b = c) : k == 4 ? (r = x, b = c) : (r = c, b = x)); auto q = [&](double v) { return uint32_t(std::clamp((v + m) * 255 + .5, 0., 255.)); }; return q(r) << 16 | q(g) << 8 | q(b); }
static uint32_t shift(uint32_t rgb, Palette p) {
  double r = (rgb >> 16 & 255) / 255., g = (rgb >> 8 & 255) / 255., b = (rgb & 255) / 255., hi = std::max({r, g, b}), lo = std::min({r, g, b}), d = hi - lo; if (d < .035) return rgb; double l = (hi + lo) / 2, s = d / (1 - std::fabs(2 * l - 1)), h = hi == r ? std::fmod((g - b) / d + 6, 6.) : hi == g ? (b - r) / d + 2 : (r - g) / d + 4; h *= 60;
  double mid = 0, swing = 0, more = 1; switch (p.tone) { case Shade::Warm: mid = 34; swing = 16; more = .82; break; case Shade::Cool: mid = 206; swing = 34; more = .92; break; case Shade::Modern: mid = 272; swing = 56; more = 1.06; break; case Shade::Pastel: mid = h; more = .50; break; case Shade::Chosen: mid = p.hue; swing = 24; more = .78; break; default: return rgb; }
  double off = (h - mid) * 3.14159265358979 / 180; h = std::fmod(mid + swing * std::sin(off) + 720, 360.);  // sinusul: culorile vecine rămân vecine pe tot cercul
  s = std::clamp(s * more, 0., 1.); double want = luminance_of(rgb), a = 0, z = 1; for (int i = 0; i < 12; ++i) { double m = (a + z) / 2; (luminance_of(from_hsl(h, s, m)) < want ? a : z) = m; } return from_hsl(h, s, (a + z) / 2);
}
uint32_t toned_rgb(uint32_t c) {
  uint32_t now = g_now; if (now >> 16 == 0 || t_natural) return c; c &= 0xFFFFFF; static thread_local std::unordered_map<uint32_t, uint32_t> memo; static thread_local uint32_t of = ~0u; if (of != now || memo.size() > 6000) { memo.clear(); of = now; } if (auto i = memo.find(c); i != memo.end()) return i->second; { std::lock_guard l(g_lock); if (std::binary_search(g_keep.begin(), g_keep.end(), c)) return memo[c] = c; } return memo[c] = shift(c, {Shade(now >> 16), int(now & 0xFFFF)});
}
uint32_t toned(uint32_t c) { return toned_rgb(c >> 8) << 8 | (c & 255); }
void tone_pixels(std::vector<uint32_t>& v, int w, int h) {  // un tabel de 33 x 33 x 33, apoi amestec între vecini, pe mai multe fire
  auto p = palette_now(); if (p.tone == Shade::Own) return; constexpr int N = 33; static std::vector<std::array<float, 3>> T; T.resize(N * N * N); auto fill = [&](int from, int to) { for (int r = from; r < to; ++r) for (int g = 0; g < N; ++g) for (int b = 0; b < N; ++b) { auto q = [](int i) { return uint32_t(std::min(255, i * 8)); }; uint32_t c = shift(q(r) << 16 | q(g) << 8 | q(b), p); T[size_t((r * N + g) * N + b)] = {float(c >> 16 & 255), float(c >> 8 & 255), float(c & 255)}; } };
  int n = std::clamp(int(std::thread::hardware_concurrency()) / 2, 1, 6); auto all = [&](int count, auto f) { std::vector<std::thread> t; for (int i = 0; i < n; ++i) t.emplace_back(f, count * i / n, count * (i + 1) / n); for (auto& x : t) x.join(); }; all(N, fill);
  all(h, [&](int y0, int y1) { for (int y = y0; y < y1; ++y) for (int x = 0; x < w; ++x) { auto& c = v[size_t(y) * w + x]; float r = (c >> 16 & 255) / 8.f, g = (c >> 8 & 255) / 8.f, b = (c & 255) / 8.f; int a = std::min(int(r), N - 2), e = std::min(int(g), N - 2), d = std::min(int(b), N - 2); r -= a; g -= e; b -= d; uint32_t o = c & 0xFF000000; for (int k = 0; k < 3; ++k) { auto at = [&](int i, int j, int m) { return T[size_t(((a + i) * N + e + j) * N + d + m)][size_t(k)]; }; float s = (at(0, 0, 0) * (1 - b) + at(0, 0, 1) * b) * (1 - g) + (at(0, 1, 0) * (1 - b) + at(0, 1, 1) * b) * g, z = (at(1, 0, 0) * (1 - b) + at(1, 0, 1) * b) * (1 - g) + (at(1, 1, 0) * (1 - b) + at(1, 1, 1) * b) * g; o |= uint32_t(std::clamp(s * (1 - r) + z * r + .5f, 0.f, 255.f)) << (16 - 8 * k); } c = o; } });
}
static constexpr const char* kIds[kTones] = {"", "calde", "reci", "moderne", "blande", "alese"};
std::string palette_id(Palette p) { return p.tone == Shade::Chosen ? "alese-" + std::to_string(p.hue) : kIds[int(p.tone)]; }
static int hue_from(Shade t) { return t == Shade::Cool ? 206 : t == Shade::Modern ? 272 : t == Shade::Pastel ? 330 : 34; }  // „Alese” pornește de la culorile de acum; de la ale temei, de la cald
Palette palette_from(const std::string& s) { if (s.starts_with("alese")) { int h = s.size() > 6 ? atoi(s.c_str() + 6) : 34; return {Shade::Chosen, std::clamp(h, 0, 359)}; } for (int i = 1; i < kTones; ++i) if (s == kIds[i]) return {Shade(i), hue_from(Shade(i))}; return {Shade::Own, hue_from(Shade::Own)}; }
