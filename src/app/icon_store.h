// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/apps.h"
// Iconițele deja cerute de la Windows, păstrate pe disc: bara pornește cu ele gata, iar programul nu mai ține în memorie ce încarcă Windows ca să le facă.
class IconStore {
 public:
  explicit IconStore(std::filesystem::path dir) : dir_(std::move(dir)) {}
  Picture get(const std::wstring& key, const std::wstring& source, int px) const;  // goală dacă lipsește, e stricată, e mai veche de 7 zile sau programul s-a schimbat
  void put(const std::wstring& key, int px, const Picture&) const; void tidy() const; const std::filesystem::path& dir() const { return dir_; } std::filesystem::path file(const std::wstring& key, int px) const;
 private:
  std::filesystem::path dir_;
};
// Ajutorul: „app.exe --iconite fișier” cere iconițele de la Windows, le pune în depozit și se închide. Memoria folosită de Windows pentru ele pleacă odată cu el.
struct IconWant { std::wstring key, target; bool operator==(const IconWant&) const = default; };
bool write_wants(const std::filesystem::path&, int px, const std::vector<IconWant>&); std::vector<IconWant> read_wants(const std::filesystem::path&, int& px);
void icon_helper(const std::filesystem::path& request);              // rulează în ajutor
HANDLE ask_icons(const IconStore&, int px, const std::vector<IconWant>&);  // pornește ajutorul; nullptr dacă nu se poate
int icon_step(int px);     // mărimea cerută de la Windows, în trepte, ca reglarea iconițelor să nu le ceară din nou la fiecare pas
void give_back_memory();  // dă înapoi Windows-ului memoria eliberată de noi și încă nefolosită
