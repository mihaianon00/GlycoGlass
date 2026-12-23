// SPDX-License-Identifier: GPL-3.0-only
#include "core/plain_words.h"
#include "core/format_ro.h"
#include <algorithm>
#include <cwctype>
std::string plain_words(const std::string& q) {  // litere mici, fără diacritice, un singur spațiu între cuvinte
  std::wstring w = wide(q); std::string r = " "; for (wchar_t c : w) { c = wchar_t(std::towlower(c)); switch (c) { case L'ă': case L'â': c = L'a'; break; case L'î': c = L'i'; break; case L'ș': case L'ş': c = L's'; break; case L'ț': case L'ţ': c = L't'; break; default: break; } bool letter = (c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9'); if (letter) r += char(c); else if (r.back() != ' ') r += ' '; } if (r.back() != ' ') r += ' '; return r;
}
size_t best_word(const std::string& t, const std::vector<const char*>& v) { size_t best = 0; for (auto w : v) if (t.find(" " + std::string(w)) != t.npos) best = std::max(best, std::string(w).size()); return best; }
