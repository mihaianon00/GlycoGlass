// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <windows.h>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>
// Fundalul temei. Cel vechi se copiază și se pune la loc când tema se oprește.
struct Walls {  // Windows sau, în teste, unul prefăcut
  virtual ~Walls() = default; virtual std::vector<std::wstring> screens() = 0; virtual std::wstring get(const std::wstring& screen) = 0; virtual bool put(const std::wstring& screen, const std::wstring& file) = 0;
  virtual SIZE size(const std::wstring& screen) = 0; virtual int fit() = 0; virtual void fit(int) = 0; virtual bool still() = 0;  // still: o poză obișnuită, nu una care se schimbă singură
};
std::unique_ptr<Walls> windows_walls();
std::string wall_now(const std::filesystem::path& dir);                                           // fundalul nostru pus acum; gol = niciunul
bool wall_is_ours(const std::wstring& file);
bool wall_saved(const std::filesystem::path& dir);                                             // avem de pus ceva la loc
using WallPicture = std::function<std::filesystem::path(SIZE)>;  // poza pentru un monitor de mărimea asta
bool put_winter(Walls&, const std::filesystem::path& dir, const WallPicture&);  // fiecare monitor primește poza lui; fals: nu s-a schimbat nimic
std::string screens_shape(); std::string wall_shape(const std::filesystem::path& dir);  // ce monitoare sunt legate acum; pentru ce monitoare e fundalul pus. Altele = se desenează din nou
bool put_back(Walls&, const std::filesystem::path& dir);                                       // o alegere mai nouă a omului nu se atinge
bool can_change_wall();
int wallpaper_helper(const std::wstring& what, const std::filesystem::path& dir);              // un fundal de-al nostru sau „scoate”, într-un proces scurt, ca poza mare să nu stea în program
