// SPDX-License-Identifier: GPL-3.0-only
#include "core/launch_model.h"
#include "core/language.h"
#include "core/format_ro.h"
#include <set>
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cwctype>
#include <format>
std::wstring fold(const std::wstring& s) {
  if (s.empty()) return s; int n = NormalizeString(NormalizationD, s.c_str(), int(s.size()), nullptr, 0); std::wstring d(size_t(std::max(n, 1)), 0); n = NormalizeString(NormalizationD, s.c_str(), int(s.size()), d.data(), int(d.size())); if (n <= 0) d = s; else d.resize(size_t(n));
  std::wstring r; for (wchar_t c : d) if (!(c >= 0x300 && c <= 0x36F)) r += c; if (!r.empty()) CharLowerBuffW(r.data(), DWORD(r.size())); return r;
}
static bool has(const std::wstring& s, std::initializer_list<const wchar_t*> v) { for (auto x : v) if (s.find(x) != s.npos) return true; return false; }
LaunchCat category_of(const std::wstring& name, const std::wstring& target) {
  auto n = fold(name), a = n + L" " + fold(target); if (has(n, {L"chrome", L"edge", L"firefox", L"brave", L"opera", L"vivaldi", L"safari", L"browser", L"torrent", L"vpn"})) return LaunchCat::Web;
  if (has(a, {L"whatsapp", L"telegram", L"messenger", L"discord", L"signal", L"skype", L"zoom", L"teams", L"outlook", L"thunderbird", L"facebook", L"instagram", L"tiktok", L"viber", L"mail"})) return LaunchCat::Social;
  if (has(a, {L"chatgpt", L"claude", L"gemini", L"copilot", L"visual studio", L"vs code", L"code.exe", L"cursor", L"git", L"python", L"node", L"terminal", L"powershell", L"docker", L"android studio", L"word", L"excel", L"powerpoint", L"onenote", L"libreoffice", L"writer", L"notepad", L"joplin", L"obsidian", L"notion", L"acrobat", L"pdf", L"notite", L"sticky"})) return LaunchCat::Work;
  if (has(a, {L"spotify", L"vlc", L"music", L"muzica", L"media", L"photo", L"poze", L"fotografii", L"gimp", L"paint", L"camera", L"video", L"youtube", L"netflix", L"steam", L"xbox", L"game", L"joc", L"obs", L"audacity", L"clipchamp", L"sound", L"player", L"photoshop", L"premiere", L"blender", L"inkscape"})) return LaunchCat::Media; return LaunchCat::Tools;
}
bool worth_showing(const std::wstring& name, const std::wstring& target) {
  auto n = fold(name), t = fold(target); if (name.empty() || target.empty()) return false; if (has(n, {L"uninstall", L"dezinstal", L"readme", L"read me", L"release notes", L"license", L"licenta", L"documentation", L"user guide", L"user manual", L"changelog", L"website", L"web site", L"home page", L" help", L"faq"})) return false;
  if (t.starts_with(L"http")) return false; for (auto e : {L".url", L".txt", L".pdf", L".chm", L".htm", L".html", L".rtf"}) if (t.ends_with(e)) return false; return true;
}
void sort_apps(std::vector<LaunchApp>& v) { std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return CompareStringEx(L"ro-RO", LINGUISTIC_IGNORECASE | SORT_DIGITSASNUMBERS, a.name.c_str(), -1, b.name.c_str(), -1, nullptr, nullptr, 0) == CSTR_LESS_THAN; }); }
void add_missing(std::vector<LaunchApp>& all, const std::vector<LaunchApp>& more) { std::set<std::wstring> have; for (auto& a : all) have.insert(fold(a.name)); for (auto& m : more) if (!m.name.empty() && !m.target.empty() && have.insert(fold(m.name)).second) all.push_back(m); }
static int score(const std::wstring& n, const std::wstring& q) {
  if (n.starts_with(q)) return 5; bool start = true; std::wstring first; int best = 0; for (size_t i = 0; i < n.size(); ++i) { bool w = std::iswalnum(n[i]) != 0; if (w && start) { first += n[i]; if (n.compare(i, q.size(), q) == 0) best = 4; } start = !w; } if (best) return best; if (n.find(q) != n.npos) return 3; if (q.size() > 1 && first.starts_with(q)) return 2;
  size_t k = 0; for (wchar_t c : n) if (k < q.size() && c == q[k]) ++k; return q.size() > 2 && k == q.size() ? 1 : 0;  // literele, în ordine
}
std::vector<int> pick_apps(const std::vector<LaunchApp>& v, LaunchCat c, const std::wstring& query) {
  auto q = fold(query); while (!q.empty() && q.back() == L' ') q.pop_back(); std::vector<int> r; if (q.empty()) { for (size_t i = 0; i < v.size(); ++i) if (c == LaunchCat::All || (c == LaunchCat::Pinned ? v[i].pinned : v[i].cat == c)) r.push_back(int(i)); return r; }
  std::vector<std::pair<int, int>> s; for (size_t i = 0; i < v.size(); ++i) if (int k = score(fold(v[i].name), q)) s.push_back({k, int(i)}); std::stable_sort(s.begin(), s.end(), [](auto& a, auto& b) { return a.first > b.first; }); if (!s.empty() && s[0].first > 1) std::erase_if(s, [](auto& x) { return x.first == 1; }); for (auto& x : s) r.push_back(x.second); return r;
}
namespace {
struct Calc {  // adunări, înmulțiri, paranteze, procente
  const std::wstring& s; size_t i = 0; bool ok = true; int ops = 0, deep = 0;
  void skip() { while (i < s.size() && s[i] == L' ') ++i; } bool eat(wchar_t c) { skip(); if (i < s.size() && s[i] == c) { ++i; return true; } return false; }
  double number() { skip(); size_t a = i; std::wstring t; bool dot = false; while (i < s.size() && (std::iswdigit(s[i]) || ((s[i] == L',' || s[i] == L'.') && !dot))) { if (!std::iswdigit(s[i])) dot = true; t += std::iswdigit(s[i]) ? s[i] : L'.'; ++i; } if (i == a || t == L"." || t.size() > 18) { ok = false; return 0; } double v = _wtof(t.c_str()); if (eat(L'%')) { v /= 100; ++ops; } return v; }
  double one() { if (++deep > 40) { ok = false; return 0; } double v; if (eat(L'-')) v = -one(); else if (eat(L'(')) { v = sum(); if (!eat(L')')) ok = false; } else v = number(); --deep; return v; }
  double mul() { double v = one(); for (;;) { if (eat(L'*') || eat(L'×') || eat(L'x')) { ++ops; v *= one(); } else if (eat(L'/') || eat(L':') || eat(L'÷')) { ++ops; double d = one(); if (d == 0) { ok = false; return 0; } v /= d; } else return v; if (!ok) return 0; } }
  double sum() { double v = mul(); for (;;) { if (eat(L'+')) { ++ops; v += mul(); } else if (eat(L'-') || eat(L'−')) { ++ops; v -= mul(); } else return v; if (!ok) return 0; } }
};
}
std::optional<double> calculate(const std::wstring& s) { if (s.size() < 3 || s.size() > 80) return {}; Calc c{s}; double v = c.sum(); c.skip(); if (!c.ok || c.i != s.size() || !c.ops || !std::isfinite(v)) return {}; return v; }
std::wstring show_number(double v) { auto t = std::format(L"{:.10g}", std::fabs(v) < 1e-12 ? 0.0 : v); std::replace(t.begin(), t.end(), L'.', decimal_sign()); if (t.find(L'e') != t.npos) return t; auto end = t.find(decimal_sign()); if (end == t.npos) end = t.size(); size_t from = t[0] == L'-' ? 1 : 0; for (size_t i = end; i > from + 3; i -= 3) if (end - from > 4) t.insert(i - 3, 1, thousand_sign()); return t; }
std::string save_apps(const std::vector<LaunchApp>& v) { std::string r; for (auto& a : v) if ((a.name + a.target).find_first_of(L"\t\r\n") == std::wstring::npos) r += narrow(a.name) + "\t" + narrow(a.target) + "\n"; return r; }
std::vector<LaunchApp> read_apps(const std::string& t) { std::vector<LaunchApp> v; size_t at = 0; while (at < t.size() && v.size() < 3000) { auto e = t.find('\n', at); if (e == t.npos) break; auto l = t.substr(at, e - at); at = e + 1; auto k = l.find('\t'); if (k == l.npos || !k || k + 1 >= l.size()) continue; LaunchApp a; a.name = wide(l.substr(0, k)); a.target = wide(l.substr(k + 1)); if (!(a.target.size() > 3 && a.target[1] == L':') && !worth_showing(a.name, a.target)) continue; a.cat = category_of(a.name, a.target); v.push_back(std::move(a)); } return v; }
