// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
#include <vector>
// Cartonașele lui Iris: sănătatea femeii cu diabet, din surse oficiale, trecute pe fiecare. Stau pe laptop. Nu spun doze; „doctor” spune când mergi la medic.
struct IrisCard { int group; const wchar_t *ask, *say, *doctor, *source; bool urgent; std::vector<const char*> words; };  // urgent: textul pentru medic se arată cu roșu
inline constexpr int kIrisGroups = 5; const std::vector<IrisCard>& iris_cards(); int iris_find(const std::string& question);  // -1: nu avem
