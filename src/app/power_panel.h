// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/installed.h"
#include "app/menu.h"
// Butonul de oprire: repaus, repornire, oprire. Ce închide programele întreabă întâi.
inline constexpr float kPowerAskW = 440, kPowerAskH = 208;
std::vector<MenuRow> power_rows(std::function<void(Power)>, bool with_note = true);  // with_note: pe primul rând scrie că alarmele tac cât laptopul doarme sau e oprit
bool power_asks(Power);                                                             // repausul și blocarea nu pierd nimic, deci nu întreabă
// „Ieșire”: ecranul pleacă, dar alarmele pot rămâne. Numai „Oprește tot” le oprește și pe ele.
inline constexpr float kLeaveW = 520, kLeaveH = 392; struct LeaveView { bool autostart = false; std::function<void()> stay, stop, cancel; std::function<void(bool)> set_autostart; }; void build_leave(Ui&, const LeaveView&);
struct AskBox { std::wstring title, text, yes, no; bool warn = false; std::function<void()> go, shut; }; inline constexpr float kQuestionW = 460; float ask_height(const AskBox&, const Theme&); void build_ask(Ui&, const AskBox&);  // o întrebare de-a noastră, în locul ferestrei albe din Windows; no gol = numai o veste
void build_power_ask(Ui&, Power, std::function<void()> yes, std::function<void()> no);
