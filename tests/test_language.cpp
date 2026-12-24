// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "core/format_ro.h"
#include "core/language.h"
#include "core/strings_ro.h"
#include <windows.h>
#include <cstring>
#include <fstream>
#include <sstream>
namespace fs = std::filesystem;
static std::string all_texts(const wchar_t* file = L"strings_ro.h") { std::ifstream i(fs::path(SRC_DIR) / L"src" / L"core" / file, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
// Textele dintre ghilimele L"…", în ordine, fiecare cu locul lui
static std::vector<std::pair<size_t, std::string>> literals(const std::string& t) { std::vector<std::pair<size_t, std::string>> v; for (size_t i = 0; (i = t.find("L\"", i)) != t.npos;) { size_t k = i + 2; std::string s; while (k < t.size() && t[k] != '"') { if (t[k] == '\\') s += t[k++]; s += t[k++]; } v.push_back({i, s}); i = k + 1; } return v; }
TEST(language_every_text_has_both) {  // niciun text fără pereche, iar locurile de completat sunt aceleași în amândouă limbile
  for (auto file : {L"strings_ro.h", L"guide.cpp"}) { auto t = all_texts(file); auto v = literals(t); size_t pairs = 0, alone = 0; auto count = [](const std::string& s, const char* w) { size_t n = 0, k = 0; while ((k = s.find(w, k)) != s.npos) { ++n; k += strlen(w); } return n; };
  for (size_t i = 0; i < v.size(); ++i) { if (v[i].first < 2 || t.substr(v[i].first - 2, 2) != "T(" || i + 1 >= v.size()) { ++alone; continue; } auto &a = v[i].second, &b = v[++i].second; ++pairs; bool ok = !a.empty() && !b.empty(); for (auto w : {"{}", "#", "\\n"}) ok &= count(a, w) == count(b, w); auto sp = [](const std::string& s) { return (s.front() == ' ') + 2 * (s.back() == ' '); }; ok = ok && sp(a) == sp(b); if (!ok) printf("  nepotrivire: %s | %s\n", a.c_str(), b.c_str()); CHECK(ok); for (auto w : {"ă", "î", "ș", "ț", "Ș", "Ț", "Î"}) if (b.find(w) != b.npos) { printf("  a rămas în română: %s\n", b.c_str()); CHECK(false); } }
  printf("  %zu texte în două limbi\n", pairs); CHECK(file[0] == L'g' ? pairs > 140 && alone == 0 : pairs > 990 && alone == 6); } }  // cele singure: numele celor două limbi și ale celor patru aplicații de pe telefon
TEST(language_choice) { TmpDir d; CHECK(save_language(d.p, true)); std::ifstream i(d.p / L"limba.txt"); std::string t; i >> t; CHECK(t == "en"); CHECK(!guess_english(L"ro-RO", L"ro-RO") && !guess_english(L"en-US", L"ro-RO") && !guess_english(L"ro-RO", L"en-US") && guess_english(L"en-US", L"en-GB") && guess_english(L"de-DE", L"de-DE")); CHECK(fill(L"acum {}", L"2 min") == L"acum 2 min" && fill(L"{} ago", L"2 min") == L"2 min ago" && fill(L"nimic", L"x") == L"nimic"); }
TEST(language_numbers) { CHECK(number_ro(2.1, 1) == (speak_english() ? L"2.1" : L"2,1")); CHECK(format_value(120, true) == (speak_english() ? L"6.7" : L"6,7")); CHECK(minutes_text(2 * 86'400'000ll) == (speak_english() ? L"2 d 0 h" : L"2 z 0 h")); }
