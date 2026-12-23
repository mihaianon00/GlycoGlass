// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "app/wallpaper.h"
#include <windows.h>
#include <fstream>
#include <map>
namespace fs = std::filesystem;
namespace {
struct FakeWalls : Walls {
  std::map<std::wstring, std::wstring> at; int pos = 4, puts = 0; bool plain = true, broken = false;
  std::vector<std::wstring> screens() override { std::vector<std::wstring> v; for (auto& x : at) v.push_back(x.first); return v; } std::wstring get(const std::wstring& s) override { return at.count(s) ? at[s] : L""; } bool put(const std::wstring& s, const std::wstring& f) override { if (broken) return false; ++puts; at[s] = f; return true; } int fit() override { return pos; } void fit(int p) override { pos = p; } bool still() override { return plain; }
};
struct WallRig { fs::path d; FakeWalls w; fs::path pic, mine; WallRig() { static int n = 0; d = fs::temp_directory_path() / ("dl_fundal_" + std::to_string(GetCurrentProcessId()) + "_" + std::to_string(n++)); fs::create_directories(d / "poze"); pic = file(d / L"fundal" / L"iarna-10x10.png", "iarna"); mine = file(d / L"poze" / L"munte.jpg", "poza mea"); w.at[L"A"] = mine.wstring(); w.pos = 3; } ~WallRig() { std::error_code e; fs::remove_all(d, e); }
  static fs::path file(const fs::path& p, const char* t) { fs::create_directories(p.parent_path()); std::ofstream(p) << t; return p; } };
}
TEST(wallpaper_put_and_back) { WallRig r; CHECK(put_winter(r.w, r.d, r.pic)); CHECK(r.w.at[L"A"] == r.pic.wstring()); CHECK(wall_saved(r.d)); CHECK(put_winter(r.w, r.d, r.pic)); CHECK(put_back(r.w, r.d)); CHECK(r.w.at[L"A"] == r.mine.wstring()); CHECK(r.w.pos == 3); CHECK(!wall_saved(r.d)); CHECK(!put_back(r.w, r.d)); }
TEST(wallpaper_newer_choice_is_kept) { WallRig r; put_winter(r.w, r.d, r.pic); r.w.at[L"A"] = L"C:\\alta.jpg"; r.w.pos = 2; put_back(r.w, r.d); CHECK(r.w.at[L"A"] == L"C:\\alta.jpg"); CHECK(r.w.pos == 2); CHECK(!wall_saved(r.d)); }
TEST(wallpaper_original_deleted_uses_copy) { WallRig r; put_winter(r.w, r.d, r.pic); fs::remove(r.mine); CHECK(put_back(r.w, r.d)); auto f = r.w.at[L"A"]; CHECK(fs::exists(f)); std::ifstream i(f); std::string s; std::getline(i, s); CHECK(s == "poza mea"); }
TEST(wallpaper_windows_cache_uses_copy) { WallRig r; auto c = WallRig::file(r.d / L"Microsoft" / L"Windows" / L"Themes" / L"TranscodedWallpaper", "din cache"); r.w.at[L"A"] = c.wstring(); CHECK(put_winter(r.w, r.d, r.pic)); std::ofstream(c) << "suprascris"; CHECK(put_back(r.w, r.d)); CHECK(r.w.at[L"A"] != c.wstring()); std::ifstream i(r.w.at[L"A"]); std::string s; std::getline(i, s); CHECK(s == "din cache"); }
TEST(wallpaper_changing_background_is_left_alone) { WallRig r; r.w.plain = false; CHECK(!put_winter(r.w, r.d, r.pic)); CHECK(r.w.puts == 0); CHECK(!wall_saved(r.d)); }
TEST(wallpaper_no_copy_no_change) { WallRig r; r.w.at[L"A"] = L"C:\\nu\\exista.jpg"; CHECK(!put_winter(r.w, r.d, r.pic)); CHECK(r.w.puts == 0); }
TEST(wallpaper_two_screens_and_plain_colour) { WallRig r; r.w.at[L"B"] = L""; CHECK(put_winter(r.w, r.d, r.pic)); CHECK(r.w.at[L"B"] == r.pic.wstring()); CHECK(put_back(r.w, r.d)); CHECK(r.w.at[L"A"] == r.mine.wstring()); CHECK(r.w.at[L"B"].empty()); }
TEST(wallpaper_back_failed_tries_again) { WallRig r; put_winter(r.w, r.d, r.pic); r.w.broken = true; CHECK(!put_back(r.w, r.d)); CHECK(wall_saved(r.d)); r.w.broken = false; CHECK(put_back(r.w, r.d)); }
