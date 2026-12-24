// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include <map>
#include <fstream>
#include "helpers.h"
#include "core/season.h"
#include "app/backdrop.h"
#include "app/sign.h"
#include "app/wallpaper.h"
#include "ui/canvas.h"
#include <windows.h>
#include <algorithm>
#include <set>
TEST(backdrop_every_one_draws) { for (auto& b : backdrops()) { auto v = draw_backdrop(b.id, 240, 150); CHECK(v.size() == 240 * 150); std::set<uint32_t> c(v.begin(), v.end()); CHECK(c.size() > 300); CHECK(std::all_of(v.begin(), v.end(), [](uint32_t p) { return p >> 24 == 255; })); CHECK(draw_backdrop(b.id, 240, 150) == v); } }
TEST(backdrop_follows_theme_unless_chosen) { Settings s; CHECK(backdrop_for(s, "sticla") == "curent"); CHECK(backdrop_for(s, "craciun") == "iarna"); s.look.pictures["craciun"] = "amurg"; CHECK(backdrop_for(s, "craciun") == "amurg"); s.look.pictures["sticla"] = "nu exista"; CHECK(backdrop_for(s, "sticla") == "curent"); s.look.pictures["sticla"] = "windows"; CHECK(backdrop_for(s, "sticla").empty() && wall_key(s, "sticla").empty()); CHECK(backdrop_for(s, "flori") == "flori"); s.look.backdrop = false; CHECK(backdrop_for(s, "sticla").empty()); }
TEST(backdrop_full_size) { auto t = GetTickCount64(); auto v = draw_backdrop("curent", 3072, 1920); auto ms = GetTickCount64() - t; printf("  %llu ms pentru tot ecranul\n", ms); CHECK(ms < 20'000); wchar_t d[300]; if (GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) for (auto& b : backdrops()) CHECK(save_jpg(std::filesystem::path(d) / (std::string("fundal-") + b.id + ".jpg"), draw_backdrop(b.id, 768, 480), 768, 480)); if (GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) for (auto n : {"curent", "iarna", "amurg"}) save_jpg(std::filesystem::path(d) / (std::string("mare-") + n + ".jpg"), draw_backdrop(n, 3072, 1920), 3072, 1920); }
TEST(backdrop_files_are_ours) { CHECK(wall_is_ours(L"C:\\x\\fundal\\fundal-curent-3072x1920.jpg")); CHECK(wall_is_ours(L"C:\\x\\iarna-3072x1920.png")); CHECK(!wall_is_ours(L"C:\\poze\\munte.jpg")); CHECK(!wall_is_ours(L"")); }
TEST(backdrop_name_on_every_one) {  // numele se vede pe fiecare fundal, numai în colțul lui
  Settings s; CHECK(wall_key(s, "sticla") != "curent"); CHECK(key_backdrop(wall_key(s, "spatial")) == "spatial"); s.look.name = false; CHECK(wall_key(s, "sticla") == "curent"); s.look.backdrop = false; CHECK(wall_key(s, "sticla").empty()); s = {}; wchar_t d[300]; bool save = GetEnvironmentVariableW(L"DL_SHOTS", d, 300) > 0;
  for (auto& b : backdrops()) { s.look.pictures["sticla"] = b.id; auto plain = draw_wall(b.id, 768, 480), named = draw_wall(wall_key(s, "sticla"), 768, 480); int in = 0, out = 0; for (int y = 0; y < 480; ++y) for (int x = 0; x < 768; ++x) if (plain[size_t(y) * 768 + x] != named[size_t(y) * 768 + x]) ++(x < 310 && y < 100 ? in : out); CHECK(in > 900); CHECK(out == 0); if (save) { auto v = draw_wall(wall_key(s, "sticla"), 1536, 960); std::vector<uint32_t> cut; for (int y = 20; y < 200; ++y) cut.insert(cut.end(), v.begin() + ptrdiff_t(y) * 1536 + 20, v.begin() + ptrdiff_t(y) * 1536 + 620); save_png(std::filesystem::path(d) / (std::string("nume-") + b.id + ".png"), cut, 600, 180); } }
  auto tiny = draw_backdrop("curent", 136, 86), same = tiny; write_name(same, 136, 86, "curent"); CHECK(same == tiny); }
static Settings from_text(TmpDir& t, const std::string& look) { Settings s; s.widgets = default_layout(Therapy::Pens); s.theme = "flori"; CHECK(save_settings(t.p, s)); std::string x; { std::ifstream f(t.p / "settings.json", std::ios::binary); x.assign(std::istreambuf_iterator<char>(f), {}); } auto at = x.find("\"pictures\":{}"); CHECK(at != x.npos); x.replace(at, 13, look); { std::ofstream f(t.p / "settings.json", std::ios::binary); f << x; } return load_settings(t.p); }
TEST(backdrop_each_theme_keeps_its_own) {  // văzut la Dan: „Amurg” ales la Flori apărea în toate temele
  Settings s; s.fx.holidays = false; s.widgets = default_layout(Therapy::Pens); Day d{2026, 7, 1}; const char* all[] = {"sticla", "spatial", "craciun", "flori", "jungla", "copii", "jucatori"}; std::map<std::string, std::string> own; for (auto id : all) own[id] = backdrop_for(s, id);
  pick_theme(s, "flori", d); set_picture(s, "amurg"); for (auto id : all) CHECK(backdrop_for(s, id) == (std::string(id) == "flori" ? "amurg" : own[id])); pick_theme(s, "sticla", d); set_picture(s, "matase"); pick_theme(s, "jungla", d); set_picture(s, "windows");
  TmpDir t; CHECK(save_settings(t.p, s)); auto q = load_settings(t.p); CHECK(q.look.pictures == s.look.pictures && q.look.pictures.size() == 3); CHECK(backdrop_for(q, "flori") == "amurg" && backdrop_for(q, "sticla") == "matase" && backdrop_for(q, "jungla").empty() && backdrop_for(q, "craciun") == "iarna" && backdrop_for(q, "copii") == "copii");
  pick_theme(q, "flori", d); set_picture(q, ""); CHECK(backdrop_for(q, "flori") == own["flori"] && backdrop_for(q, "sticla") == "matase"); }
TEST(backdrop_old_choice_stays_with_its_theme) {
  { TmpDir t; auto q = from_text(t, "\"picture\":\"amurg\""); CHECK(q.look.pictures.size() == 1 && backdrop_for(q, "flori") == "amurg" && backdrop_for(q, "sticla") == "curent" && backdrop_for(q, "craciun") == "iarna"); }
  { TmpDir t; auto q = from_text(t, "\"picture\":\"holo\""); CHECK(q.look.pictures.empty()); } { TmpDir t; auto q = from_text(t, "\"picture\":\"\""); CHECK(q.look.pictures.empty()); }
  TmpDir t; Settings s; s.widgets = default_layout(Therapy::Pens); s.look.backdrop = false; CHECK(save_settings(t.p, s)); std::string x; { std::ifstream f(t.p / "settings.json", std::ios::binary); x.assign(std::istreambuf_iterator<char>(f), {}); } x.replace(x.find("\"pictures\":{}"), 13, "\"picture\":\"\""); { std::ofstream f(t.p / "settings.json", std::ios::binary); f << x; }
  auto q = load_settings(t.p); for (auto id : {"sticla", "flori", "copii"}) CHECK(backdrop_for(q, id).empty()); CHECK(q.look.backdrop); }  // cine avea fundalul temei oprit îl are oprit peste tot, dar îl poate porni la o singură temă
