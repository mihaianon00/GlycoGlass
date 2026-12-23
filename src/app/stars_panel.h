// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/play_pieces.h"
#include "ui/panel.h"
// Panoul adultului: dă stelele pe care le-a cerut copilul. Se deschide cu un cod de patru cifre, ales de adult.
inline constexpr float kStarsW = 520, kStarsH = 560; inline constexpr const wchar_t* kAdultSlot = L"cod-adult";
struct StarPanel { bool has_code = false, open = false, changing = false, forgot = false; std::string typed; std::wstring note; std::function<void()> refresh, close, forget; std::function<bool(const std::string&)> set_code; std::function<CodeGate::R(const std::string&)> check; std::function<void(int, bool)> give; };
void build_star_panel(Ui&, const Settings&, const DayState&, StarPanel&);
