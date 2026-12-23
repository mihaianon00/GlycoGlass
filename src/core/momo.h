// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
#include <vector>
// Răspunsurile lui Momo pentru copil: scrise de noi, pe laptop, fără internet. Nu spun doze, nu spun ce să ia; la orice semn de rău trimit la un adult.
struct MomoTopic { const wchar_t *ask, *say; bool adult; std::vector<const char*> words; };  // adult: arată întâi butonul roșu; words: bucăți de cuvinte, fără diacritice, în amândouă limbile
const std::vector<MomoTopic>& momo_topics();
int momo_find(const std::string& question);  // -1: nu știm; semnele de rău au mereu întâietate
inline constexpr int kMomoUnwell = 0;        // primul subiect: „Nu mă simt bine”
