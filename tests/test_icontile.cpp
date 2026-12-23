// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "app/icon_store.h"
#include "app/icon_tile.h"
#include <windows.h>
#include <algorithm>
#include <fstream>
static Picture draw(void (*f)(Canvas&)) { Canvas c(96, 96, 1, L"Segoe UI"); f(c); return {96, 96, c.pixels()}; }
TEST(icontile_reads_the_edge) {
  auto disc = study_icon(draw([](Canvas& c) { c.circle({48, 48}, 40, 0x2AABEEFF); c.fill({36, 40, 24, 10}, 0, 0xFFFFFFFF); })); CHECK(disc.kind == IconLook::Solid); CHECK((disc.ground & 0xFFFFFF) == 0x2AABEE); CHECK(disc.box.w > 76 && disc.box.w < 84);
  auto ring = study_icon(draw([](Canvas& c) { c.clip({0, 0, 48, 96}); c.circle({48, 48}, 40, 0xE8443AFF); c.unclip(); c.clip({48, 0, 48, 96}); c.circle({48, 48}, 40, 0x2FA84FFF); c.unclip(); })); CHECK(ring.kind != IconLook::Solid);
  auto thin = study_icon(draw([](Canvas& c) { c.line({10, 10}, {86, 86}, 0xFFFFFFFF, 6); })); CHECK(thin.kind == IconLook::Free); CHECK(thin.light); }
TEST(icontile_is_a_full_tile) { auto t = tile_icon(draw([](Canvas& c) { c.circle({48, 48}, 40, 0x2AABEEFF); }), 144); CHECK(t.w == 144 && t.h == 144); auto a = [&](int x, int y) { return t.px[size_t(y) * 144 + x]; }; CHECK(a(0, 0) >> 24 == 0); CHECK(a(72, 72) >> 24 == 255); CHECK(a(14, 72) >> 24 == 255); uint32_t c = a(20, 72); CHECK((c & 255) > 180 && (c >> 16 & 255) < 90); for (auto p : t.px) if (std::max({p & 255, p >> 8 & 255, p >> 16 & 255}) > (p >> 24)) { CHECK(false); break; } }
TEST(icontile_survives_odd_input) { CHECK(tile_icon({}, 96).empty()); Picture none{8, 8, std::vector<uint32_t>(64)}; CHECK(tile_icon(none, 96).w == 8); Picture dot{1, 1, {0xFFFF0000}}; CHECK(tile_icon(dot, 96).w == 1); }
TEST(icontile_own_drawings_exist) { for (auto n : {"lansator", "fisiere", "setari", "glicemie", "asistent", "cos", "disc", "pagina", "dosar"}) CHECK(own_icon(n).w == 192); for (auto t : {"sticla", "craciun", "flori", "jungla", "cockpit"}) { CHECK(!own_icon(tinted("dosar", t)).empty()); CHECK(!own_icon(tinted("fisiere", t)).empty()); } CHECK(own_icon("nu exista").empty()); }
TEST(icontile_picture) {  // iconițele deja aduse la probă, dacă sunt
  wchar_t d[300], t[300]; if (!GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) return; GetTempPathW(300, t); std::vector<Picture> v; std::error_code e; for (auto& f : std::filesystem::directory_iterator(std::filesystem::path(t) / L"DiabetLaptop-demo-ecran" / L"iconite", e)) { if (f.path().extension() != L".icn") continue; std::ifstream i(f.path(), std::ios::binary); int32_t h[3]; i.read(reinterpret_cast<char*>(h), 12); if (h[1] < 1 || h[1] > 512) continue; Picture p{h[1], h[2], std::vector<uint32_t>(size_t(h[1]) * h[2])}; i.read(reinterpret_cast<char*>(p.px.data()), std::streamsize(p.px.size() * 4)); v.push_back(std::move(p)); }
  Canvas c(1500, 700, 1, L"Segoe UI"); c.fill({0, 0, 1500, 700}, 0, 0x14304AFF); for (size_t i = 0; i < v.size() && i < 40; ++i) { float x = 14 + float(i % 10) * 148, y = 14 + float(i / 10) * 170; c.picture(v[i].px.data(), v[i].w, v[i].h, {x, y + 30, 40, 40}); auto q = tile_icon(v[i], 96); draw_icon(c, q, {x + 44, y, 96, 96}); } CHECK(save_png(std::filesystem::path(d) / "patrate.png", c.pixels(), 1500, 700)); }
