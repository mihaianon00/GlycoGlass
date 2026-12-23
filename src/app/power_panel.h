// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/installed.h"
#include "app/menu.h"
// Butonul de oprire: repaus, repornire, oprire. Ce închide programele întreabă întâi.
inline constexpr float kPowerAskW = 440, kPowerAskH = 208;
std::vector<MenuRow> power_rows(std::function<void(Power)>, bool with_note = true);  // with_note: pe primul rând scrie că alarmele tac cât laptopul doarme sau e oprit
bool power_asks(Power);                                                             // repausul și blocarea nu pierd nimic, deci nu întreabă
void build_power_ask(Ui&, Power, std::function<void()> yes, std::function<void()> no);
