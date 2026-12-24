// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ui/panel.h"
#include <filesystem>
#include <map>
#include <string>
#include <vector>
// Pozele omului ca fundal. Păstrăm o copie micșorată, fără locul și data scrise în poză; originalul nu se atinge, iar nimic nu pleacă de pe laptop.
inline constexpr int kMyPictures = 11, kPictureSide = 5120;
void use_pictures(const std::filesystem::path& dir); const std::vector<std::string>& my_pictures(); bool is_my_picture(const std::string& id);  // use_pictures: citește ce poze sunt acum în dosarul programului
std::vector<uint32_t> my_picture(const std::string& id, int w, int h);  // umple tot; ce prisosește se taie egal din margini; gol = nu se deschide
int add_picture(const std::filesystem::path& file, const std::filesystem::path& dir);  // numărul pozei noi; 0 = nu e o poză sau nu mai e loc
void drop_picture(const std::string& id); std::string picture_id(int);
int picture_from(const std::wstring& file, const std::filesystem::path& dir);  // același lucru într-un proces scurt, ca poza mare să nu stea în program
// Ecranul „Fundal”
struct BacksView { std::string now, theme; bool own = true, all = false, busy = false; std::wstring note; std::map<std::string, std::vector<uint32_t>> pics; std::function<void(const std::string&)> pick, remove; std::function<void(bool)> for_all; std::function<void()> add, close; };  // own: a ales omul; theme: numele temei de acum; pick: gol = cel al temei, „windows” = cel din Windows
inline constexpr float kBacksW = 880; inline constexpr int kBackPw = 254, kBackPh = 160; float backs_height(); void build_backs(Ui&, BacksView&);
