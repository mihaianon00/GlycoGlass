// SPDX-License-Identifier: GPL-3.0-only
#include "app/backdrop.h"
#include "ui/palette.h"
#include "core/season.h"
#include "app/christmas.h"
#include "app/scenes.h"
#include "app/my_pictures.h"
#include "app/sign.h"
#include "core/strings_ro.h"
#include <algorithm>
#include <cmath>
#include <thread>
namespace {
struct C { float r, g, b; };
C mix(C a, C b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
C hex(uint32_t h) { auto f = [](uint32_t v) { return std::pow(v / 255.f, 2.2f); }; return {f(h >> 16 & 255), f(h >> 8 & 255), f(h & 255)}; }
float smooth(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.f, 1.f); return x * x * (3 - 2 * x); }
struct Sheet { float y, slope, amp, freq, phase, width, neck, folds, fold, drift; C a, b, c; float body, shine; };  // o fâșie: unde trece, cât se strânge, câte pliuri are
struct Look { const char* id; uint32_t top, bottom, halo; float hx, hy, hs; std::vector<Sheet> s; };
const std::vector<Look>& looks() {
  static const std::vector<Look> all = {
  {"curent",0x020A18,0x04182C,0x0A4468,.7f,.35f,.8f,{{.60f,-.50f,.10f,.8f,.5f,.62f,.30f,2.2f,.42f,.55f,hex(0x0B3FD6),hex(0x18A8E8),hex(0x7FF5E4),.85f,.5f},{.50f,-.42f,.09f,.9f,1.3f,.30f,.22f,1.6f,.45f,.8f,hex(0x3B2BE0),hex(0x2F8CFF),hex(0xC8FFF6),.55f,.6f}}},
  {"amurg",0x0C0A22,0x1E0E30,0x5A1E4A,.3f,.4f,.8f,{{.52f,.46f,.10f,.75f,2.6f,.60f,.30f,2.4f,.42f,.5f,hex(0xFF9A3C),hex(0xFF4F6B),hex(0x7A3CF0),.85f,.45f},{.44f,.38f,.08f,1.0f,1.2f,.28f,.22f,1.7f,.45f,.8f,hex(0xFFD98A),hex(0xFF7A5C),hex(0xB04CFF),.5f,.6f}}},
  {"matase",0x12040A,0x24060E,0x6A1018,.7f,.35f,.7f,{{.58f,-.48f,.10f,.8f,.7f,.58f,.30f,2.2f,.42f,.55f,hex(0x8E0F1C),hex(0xE23A3A),hex(0xFFC46A),.88f,.4f},{.52f,-.36f,.08f,1.0f,1.6f,.24f,.22f,1.6f,.45f,.8f,hex(0x0C5A38),hex(0x2FA870),hex(0xFFF0C0),.6f,.5f}}},
  {"flori",0xF9DDEA,0xFDEFE6,0xFFFFFF,.5f,.3f,.15f,{{.56f,-.46f,.10f,.8f,.9f,.66f,.34f,2.6f,.42f,.5f,hex(0xF58DB4),hex(0xFFB3C6),hex(0xFFDCB8),.55f,.05f},{.46f,-.36f,.09f,.9f,2.0f,.34f,.24f,1.8f,.45f,.8f,hex(0xB89CF5),hex(0xF99CC0),hex(0xFFD0A8),.45f,.05f}}},
  {"jungla",0x02120E,0x052418,0x0C5A34,.35f,.3f,.8f,{{.54f,.44f,.10f,.8f,2.4f,.60f,.30f,2.3f,.42f,.5f,hex(0x0B7A5A),hex(0x46C85A),hex(0xF6DE6A),.85f,.4f},{.44f,.36f,.08f,1.0f,1.0f,.26f,.22f,1.7f,.45f,.8f,hex(0x0A6F86),hex(0x23C9A0),hex(0xD6FF9A),.55f,.5f}}},
  {"spatial",0x2A1A50,0x1C1038,0x6A4AC8,.45f,.30f,.75f,{{.20f,.34f,.10f,.7f,2.9f,.62f,.26f,1.9f,.40f,.5f,hex(0x1C5E8E),hex(0x2FA0B4),hex(0x9CE8E6),.46f,.28f},{.66f,.42f,.11f,.75f,1.9f,.66f,.30f,2.6f,.42f,.55f,hex(0x6A45CC),hex(0xA868DC),hex(0xF0A0D4),.58f,.32f},{.78f,.50f,.08f,1.0f,1.0f,.26f,.20f,1.6f,.45f,.8f,hex(0x9C58D4),hex(0xE070B4),hex(0xFFD0EC),.42f,.38f}}},
  {"cockpit",0x010208,0x040A18,0x0A2A5A,.6f,.6f,.7f,{{.58f,-.30f,.08f,.8f,.4f,.50f,.18f,3.6f,.46f,.6f,hex(0x0033AA),hex(0x00D8FF),hex(0xFF2BC8),.62f,1.0f},{.50f,-.24f,.07f,1.0f,2.0f,.2f,.14f,2.2f,.46f,.9f,hex(0xFF2BD6),hex(0x5A3CFF),hex(0x00F0FF),.4f,1.0f}}}};
  return all;
}
}  // namespace
std::span<const Backdrop> backdrops() { static const Backdrop v[] = {{"curent", ro::kBackCurent}, {"amurg", ro::kBackAmurg}, {"iarna", ro::kBackIarna}, {"matase", ro::kBackMatase}, {"flori", ro::kBackFlori}, {"jungla", ro::kBackJungla}, {"copii", ro::kBackKids}, {"jucatori", ro::kBackGame}, {"cockpit", ro::kBackCockpit}, {"spatial", ro::kBackSpatial}}; return v; }
const Backdrop* find_backdrop(const std::string& id) { for (auto& b : backdrops()) if (id == b.id) return &b; return nullptr; }
std::string backdrop_for(const Settings& s, const std::string& theme) { if (!s.look.backdrop) return {}; auto& p = picture_of(s, theme); if (p == "windows") return {}; if (find_backdrop(p) || is_my_picture(p)) return p; return theme == "craciun" ? "iarna" : theme == "spatial" || theme == "flori" || theme == "jungla" || theme == "copii" || theme == "jucatori" ? theme : "curent"; }
static constexpr char kNamed[] = "+GlycoGlass-1";  // cifra crește când schimbăm desenul numelui
std::string wall_key(const Settings& s, const std::string& theme, RectI screen) { auto b = backdrop_for(s, theme); if (b.empty()) return b; if (s.look.name && name_fits(theme, s.therapy, screen)) b += kNamed; if (auto p = palette_id(palette_of(s)); !p.empty()) b += "~" + p; return b; }
std::string key_backdrop(const std::string& k) { return k.substr(0, k.find_first_of("+~")); }
std::vector<uint32_t> draw_wall(const std::string& k, int W, int H) { auto was = palette_now(); auto t = k.find('~'); use_palette(t == k.npos ? Palette{} : palette_from(k.substr(t + 1))); auto id = key_backdrop(k); auto v = is_my_picture(id) ? my_picture(id, W, H) : draw_backdrop(id, W, H); if (v.empty()) { use_palette(was); return v; } if (k.find('+') != k.npos) write_name(v, W, H, id); use_palette(was); return v; }
std::vector<uint32_t> draw_backdrop(const std::string& id, int W, int H) {
  if (id == "iarna") { Canvas c(W, H, H / 960.f, L"Segoe UI"); draw_scene(c, {0, 0, c.w(), c.h()}); auto v = c.pixels(); for (auto& p : v) p |= 0xFF000000; return v; }
  if (id == "copii") return draw_sky(W, H); if (id == "jucatori") return draw_arena(W, H);
  auto* L = &looks()[0]; for (auto& l : looks()) if (id == l.id) L = &l; std::vector<uint32_t> out(size_t(W) * H); constexpr float T = 6.2831853f; C t = hex(L->top), b = hex(L->bottom), halo = hex(L->halo);
  auto part = [&](int x0, int x1) {  // coloane întregi, ca firele de execuție să nu se calce
    std::vector<C> px(H); std::vector<float> cw(size_t(H) * 4); const int N = std::max(64, int(H * 3.2f)); uint32_t q = uint32_t(x0) * 7919 + 9;
    for (int x = x0; x < x1; ++x) {
      float u = float(x) / W; for (int y = 0; y < H; ++y) { float v = float(y) / H, dx = (u - L->hx) * 1.6f, dy = v - L->hy, d = L->hs * std::exp(-(dx * dx + dy * dy) * 4); C c = mix(t, b, smooth(0, 1, v)); px[y] = {c.r + halo.r * d, c.g + halo.g * d, c.b + halo.b * d}; }
      for (auto& s : L->s) {
        std::fill(cw.begin(), cw.end(), 0.f); float base = s.y + s.slope * (u - .5f) + s.amp * std::sin(T * s.freq * u + s.phase) + s.amp * .3f * std::sin(T * s.freq * 2.3f * u + s.phase * 1.7f), k0 = std::sin(3.14159f * (u * 1.15f + .12f + s.phase * .05f)), open = s.neck + (1 - s.neck) * k0 * k0;
        for (int i = 0; i < N; ++i) {
          float v = float(i) / (N - 1), k = v - .5f, f = T * (s.folds * k + s.drift * u) + s.phase, y = base + s.width * open * (k + s.fold * std::sin(f) / s.folds * 1.6f + s.fold * .35f * std::sin(f * 2.1f + u * 4)), Y = y * H; int r = int(std::floor(Y)); if (r < 0 || r + 1 >= H) continue; float w = Y - r;
          float low = s.shine < .1f ? .86f : .20f, light = low + (1 - low) * std::pow(.5f + .5f * std::cos(f + 1.1f), 1.6f), m = std::clamp(u * 1.05f + k * .30f, 0.f, 1.f); C c = m < .5f ? mix(s.a, s.b, smooth(0, .5f, m)) : mix(s.b, s.c, smooth(.5f, 1, m));
          float hem = smooth(0, .03f, v) * smooth(0, .03f, 1 - v), e = (.55f + .45f * hem) * H / float(N) / std::max(.12f, s.width * open) * .5f; for (int z = 0; z < 2; ++z) { float g = e * (z ? w : 1 - w); float* o = &cw[size_t(r + z) * 4]; o[0] += c.r * light * g; o[1] += c.g * light * g; o[2] += c.b * light * g; o[3] += g; } }
        for (int y = 0; y < H; ++y) { float* o = &cw[size_t(y) * 4]; float d = o[3]; if (d < 1e-4f) continue; float a = 1 - std::exp(-d * s.body), g = a / d + s.shine / d * std::min(1.6f, std::pow(std::max(0.f, d - 1.3f) * .16f, .8f)); auto& p = px[y]; p = {p.r * (1 - a) + o[0] * g, p.g * (1 - a) + o[1] * g, p.b * (1 - a) + o[2] * g}; }
      }
      for (int y = 0; y < H; ++y) { auto ch = [&](float c) { c = c < .6f ? c : 1 - .4f * std::exp(-(c - .6f) * 2.5f); q = q * 1664525 + 1013904223; return uint32_t(std::clamp(std::pow(c, 1 / 2.2f) * 255 + float(q >> 16) / 65536 - .5f + .5f, 0.f, 255.f)); }; auto& p = px[y]; out[size_t(y) * W + x] = 0xFF000000 | ch(p.r) << 16 | ch(p.g) << 8 | ch(p.b); }  // un fir de zgomot, ca trecerile line să nu facă trepte
    } };
  int n = W < 400 ? 1 : std::clamp(int(std::thread::hardware_concurrency()) / 2, 1, 8); std::vector<std::thread> v; for (int i = 0; i < n; ++i) v.emplace_back(part, W * i / n, W * (i + 1) / n); for (auto& x : v) x.join(); tone_pixels(out, W, H); return out;
}
