// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/momo.h"
#include "core/protocol.h"
#include "ui/panel.h"
// Momo răspunde copilului: întrebări gata puse, sau scrise de el.
inline constexpr float kMomoW = 660, kMomoH = 660; inline constexpr int kMomoPerPage = 8;
struct MomoPanel { int topic = 1, page = 0; bool unknown = false, low = false, voice = false; std::string question; std::function<void()> refresh, close, unwell, adult; std::function<void(const std::wstring&)> speak; };  // low: glicemia de acum e mică; adult: deschide asistentul, împreună cu un adult
std::wstring momo_answer(const MomoPanel&); void build_momo(Ui&, MomoPanel&);
