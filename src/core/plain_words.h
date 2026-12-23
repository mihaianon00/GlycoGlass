// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
#include <vector>
std::string plain_words(const std::string&);  // litere mici, fără diacritice, un singur spațiu între cuvinte și la capete
size_t best_word(const std::string& plain, const std::vector<const char*>& pieces);  // cea mai lungă bucată care începe un cuvânt; 0: niciuna
