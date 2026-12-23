// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "app/backdrop.h"
#include "app/sign.h"
#include "app/wallpaper.h"
#include "ui/canvas.h"
#include <windows.h>
#include <algorithm>
#include <set>
TEST(backdrop_every_one_draws) { for (auto& b : backdrops()) { auto v = draw_backdrop(b.id, 240, 150); CHECK(v.size() == 240 * 150); std::set<uint32_t> c(v.begin(), v.end()); CHECK(c.size() > 300); CHECK(std::all_of(v.begin(), v.end(), [](uint32_t p) { return p >> 24 == 255; })); CHECK(draw_backdrop(b.id, 240, 150) == v); } }
TEST(backdrop_follows_theme_unless_chosen) { Settings s; CHECK(backdrop_for(s, "sticla") == "curent"); CHECK(backdrop_for(s, "craciun") == "iarna"); s.look.picture = "amurg"; CHECK(backdrop_for(s, "craciun") == "amurg"); s.look.picture = "nu exista"; CHECK(backdrop_for(s, "sticla") == "curent"); s.look.backdrop = false; CHECK(backdrop_for(s, "sticla").empty()); }
TEST(backdrop_full_size) { auto t = GetTickCount64(); auto v = draw_backdrop("curent", 3072, 1920); auto ms = GetTickCount64() - t; printf("  %llu ms pentru tot ecranul\n", ms); CHECK(ms < 20'000); wchar_t d[300]; if (GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) for (auto& b : backdrops()) CHECK(save_jpg(std::filesystem::path(d) / (std::string("fundal-") + b.id + ".jpg"), draw_backdrop(b.id, 768, 480), 768, 480)); if (GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) for (auto n : {"curent", "iarna", "amurg"}) save_jpg(std::filesystem::path(d) / (std::string("mare-") + n + ".jpg"), draw_backdrop(n, 3072, 1920), 3072, 1920); }
TEST(backdrop_files_are_ours) { CHECK(wall_is_ours(L"C:\\x\\fundal\\fundal-curent-3072x1920.jpg")); CHECK(wall_is_ours(L"C:\\x\\iarna-3072x1920.png")); CHECK(!wall_is_ours(L"C:\\poze\\munte.jpg")); CHECK(!wall_is_ours(L"")); }
TEST(backdrop_name_on_every_one) {  // numele se vede pe fiecare fundal, numai în colțul lui
  Settings s; CHECK(wall_key(s, "sticla") != "curent"); CHECK(key_backdrop(wall_key(s, "spatial")) == "spatial"); s.look.name = false; CHECK(wall_key(s, "sticla") == "curent"); s.look.backdrop = false; CHECK(wall_key(s, "sticla").empty()); s = {}; wchar_t d[300]; bool save = GetEnvironmentVariableW(L"DL_SHOTS", d, 300) > 0;
  for (auto& b : backdrops()) { s.look.picture = b.id; auto plain = draw_wall(b.id, 768, 480), named = draw_wall(wall_key(s, "sticla"), 768, 480); int in = 0, out = 0; for (int y = 0; y < 480; ++y) for (int x = 0; x < 768; ++x) if (plain[size_t(y) * 768 + x] != named[size_t(y) * 768 + x]) ++(x < 310 && y < 100 ? in : out); CHECK(in > 900); CHECK(out == 0); if (save) { auto v = draw_wall(wall_key(s, "sticla"), 1536, 960); std::vector<uint32_t> cut; for (int y = 20; y < 200; ++y) cut.insert(cut.end(), v.begin() + ptrdiff_t(y) * 1536 + 20, v.begin() + ptrdiff_t(y) * 1536 + 620); save_png(std::filesystem::path(d) / (std::string("nume-") + b.id + ".png"), cut, 600, 180); } }
  auto tiny = draw_backdrop("curent", 136, 86), same = tiny; write_name(same, 136, 86, "curent"); CHECK(same == tiny); }
