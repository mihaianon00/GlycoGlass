// SPDX-License-Identifier: GPL-3.0-only
#include <cmath>
#include "check.h"
#include "app/glass.h"
#include <windows.h>
#include <algorithm>
static std::vector<uint32_t> noise(int w, int h) { std::vector<uint32_t> v(size_t(w) * h); uint32_t x = 1; for (auto& p : v) { x = x * 1664525 + 1013904223; p = 0xFF000000 | (x >> 8); } return v; }
TEST(glass_flat_center) { int w = 200, h = 120; std::vector<uint32_t> bg(size_t(w) * h, 0xFF808080); auto g = make_glass(bg, w, h, glass_style("clar", 20, 1)); auto p = g[size_t(60) * w + 100]; int r = p >> 16 & 255; CHECK(std::abs(r - (128 * .8 + 14 * .2)) <= 2); CHECK(p >> 24 == 255); }
TEST(glass_corners_clear) { auto g = make_glass(noise(200, 120), 200, 120, glass_style("clar", 20, 1)); CHECK(g[0] == 0 && g[199] == 0 && g[size_t(119) * 200] == 0 && g.back() == 0); CHECK(g[100] >> 24 > 0); }
TEST(glass_premultiplied) { auto g = make_glass(noise(90, 70), 90, 70, glass_style("mat", 30, 1)); CHECK(std::all_of(g.begin(), g.end(), [](uint32_t p) { auto a = p >> 24; return (p >> 16 & 255) <= a && (p >> 8 & 255) <= a && (p & 255) <= a; })); }
TEST(glass_same_input_same_output) { auto bg = noise(150, 90); auto s = glass_style("clar", 24, 1); CHECK(make_glass(bg, 150, 90, s) == make_glass(bg, 150, 90, s)); }
TEST(glass_contrast_hides_background) { auto a = make_glass(std::vector<uint32_t>(12000, 0xFFFFFFFF), 120, 100, glass_style("contrast", 20, 1)); CHECK(int(a[50 * 120 + 60] >> 16 & 255) < 60); }
TEST(glass_tiny) { CHECK(make_glass(noise(3, 2), 3, 2, glass_style("clar", 30, 2)).size() == 6); }
TEST(glass_speed) { auto bg = noise(1120, 732); auto s = glass_style("clar", 30, 2); auto t = GetTickCount64(); for (int i = 0; i < 3; ++i) make_glass(bg, 1120, 732, s); auto ms = (GetTickCount64() - t) / 3.0; std::printf("  sticla 1120x732: %.0f ms\n", ms);
#ifdef NDEBUG
  CHECK(ms < 50);
#endif
}
TEST(wall_fill_crops_center) { auto r = wallpaper_source({0, 0, 100, 100}, 100, 100, 400, 200, Fit::Fill); CHECK(approx(r.x, 100) && approx(r.y, 0) && approx(r.w, 200) && approx(r.h, 200)); }
TEST(wall_stretch) { auto r = wallpaper_source({50, 0, 50, 100}, 100, 100, 400, 200, Fit::Stretch); CHECK(approx(r.x, 200) && approx(r.w, 200) && approx(r.h, 200)); }
TEST(wall_center) { auto r = wallpaper_source({0, 0, 100, 100}, 100, 100, 400, 200, Fit::Center); CHECK(approx(r.x, 150) && approx(r.y, 50) && approx(r.w, 100)); }
TEST(wall_real_crop) { auto v = wallpaper_crop({80, 128, 300, 200}); CHECK(v.size() == 60000); CHECK(std::all_of(v.begin(), v.end(), [](auto p) { return p >> 24 == 255; })); }
TEST(light_wallpaper_gets_darker_so_white_text_stays_readable) {
  for (auto kind : {"clar", "mat", "contrast"}) for (uint32_t bg : {0xFFFFFFFFu, 0xFFFFE9A0u, 0xFFA8D8FFu, 0xFF808080u}) {
    std::vector<uint32_t> v(200 * 120, bg); auto s = readable(glass_style(kind, 24, 1), v); auto g = make_glass(v, 200, 120, s); auto p = g[60 * 200 + 100];
    auto lin = [](uint32_t c) { double x = c / 255.0; return x <= .04045 ? x / 12.92 : std::pow((x + .055) / 1.055, 2.4); }; double L = .2126 * lin(p >> 16 & 255) + .7152 * lin(p >> 8 & 255) + .0722 * lin(p & 255);
    CHECK(1.05 / (L + .05) >= 4.5);  // pragul obișnuit de citire ușoară
  }
}
TEST(dark_wallpaper_keeps_the_clear_glass) { std::vector<uint32_t> v(200 * 120, 0xFF101820u); CHECK(readable(glass_style("clar", 24, 1), v).tint == glass_style("clar", 24, 1).tint); }
TEST(glass_shared_background_matches_single) { int w = 200, h = 90; std::vector<uint32_t> bg(size_t(w) * h); for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) bg[size_t(y) * w + x] = 0xFF000000 | uint32_t(x) << 16 | uint32_t(y * 2) << 8 | uint32_t((x * y) & 255); auto st = glass_style("clar", 12, 1); auto one = make_glass(bg, w, h, st); Glass g(bg, w, h, st); std::vector<uint32_t> out(size_t(300) * 100); g.draw(out, 300, 40, 5, 0, 0, w, h, st.radius); bool same = true; for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x) same &= out[size_t(y + 5) * 300 + x + 40] == one[size_t(y) * w + x]; CHECK(same); CHECK(out[0] == 0); g.draw(out, 300, 250, 60, 0, 0, w, h, st.radius); g.draw(out, 300, -50, -20, 500, 500, w, h, st.radius); CHECK(out.size() == 30000); }
