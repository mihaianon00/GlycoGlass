// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
// Sărbătorile și regulile pentru efecte. Fără ferestre, ca să poată fi probate.
struct Day { int y, m, d; bool operator==(const Day&) const = default; };
Day today();
std::string active_theme(const Settings&, Day);  // Crăciun singură numai între 1 și 26 decembrie și numai dacă omul a acceptat
struct Palette; const std::string& colors_of(const Settings&, const std::string& theme); const std::string& colors_of(const Settings&); void set_colors(Settings&, const std::string&); Palette palette_of(const Settings&); const std::string& picture_of(const Settings&, const std::string& theme); void set_picture(Settings&, const std::string&); void wear_colors(const Settings&);  // wear_colors: de aici încolo, programul acesta desenează cu culorile alese
Theme theme_of(const Settings&);                 // tema de azi
int days_to_christmas(Day);                      // 0 în 25 și 26 decembrie
std::wstring days_word(int n);                   // zi, zile, de zile
std::wstring christmas_line(Day);
void pick_theme(Settings&, const std::string& id, Day); void set_holidays(Settings&, bool on, Day);  // aranjarea omului nu se schimbă
bool fit_layout(Settings&, Day, RectI area);  // adevărat dacă a schimbat aranjarea: Spațial, Copii și Jucătorii o au pe a lor, restul temelor pe a omului
bool has_christmas(const Settings&); void add_christmas(Settings&, RectI area); void remove_christmas(Settings&);  // widgeturile propuse de temă, numai la cerere; area: ecranul, unități logice
struct FxState { bool alarm = false, full_screen = false, battery = false, still = false; };  // still: animațiile sunt oprite în Windows
struct FxShow { bool snow = false, lights = false, santa = false; bool any() const { return snow || lights || santa; } };
FxShow fx_show(const Settings&, const Theme&, const FxState&);
