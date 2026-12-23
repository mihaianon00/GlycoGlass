// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <optional>
#include <string>
#include <vector>
// Lansatorul fără ferestre: ce programe se văd, în ce ordine și pe ce pagină.
enum class LaunchCat { All, Pinned, Web, Work, Social, Media, Tools };
inline constexpr int kLaunchCats = 7;
struct LaunchApp { std::wstring name, target; LaunchCat cat = LaunchCat::Tools; bool pinned = false; bool operator==(const LaunchApp&) const = default; };
std::wstring fold(const std::wstring&);                       // litere mici, fără semne: „Știri” devine „stiri”
LaunchCat category_of(const std::wstring& name, const std::wstring& target);
bool worth_showing(const std::wstring& name, const std::wstring& target);  // fără dezinstalări, documentație și pagini web
void sort_apps(std::vector<LaunchApp>&); void add_missing(std::vector<LaunchApp>& all, const std::vector<LaunchApp>& more);  // numai cele care nu sunt deja, după nume
std::vector<int> pick_apps(const std::vector<LaunchApp>&, LaunchCat, const std::wstring& query);  // cu text, categoria nu mai contează; cele mai potrivite primele
std::optional<double> calculate(const std::wstring&);         // „12,5*3” ; gol dacă nu e un calcul
std::wstring show_number(double);
std::string save_apps(const std::vector<LaunchApp>&); std::vector<LaunchApp> read_apps(const std::string&);  // lista ținută minte, ca lansatorul să apară pe loc
