// SPDX-License-Identifier: GPL-3.0-only
#include "core/news.h"
#include "core/json.h"
#include <array>
#include <cwctype>
static std::optional<std::array<int, 4>> parts(const std::string& s) {
  std::array<int, 4> v{}; size_t k = 0; int digits = 0; if (s.empty()) return {}; for (char c : s) { if (c == '.') { if (!digits || ++k >= v.size()) return {}; digits = 0; } else if (c >= '0' && c <= '9' && ++digits <= 5) v[k] = v[k] * 10 + (c - '0'); else return {}; } if (!digits) return {}; return v;
}
bool newer(const std::string& a, const std::string& b) { auto x = parts(a), y = parts(b); return x && y && *x > *y; }
bool news_due(const NewsSettings& n, int64_t now) { return n.on && n.asked && (now >= n.next_ms || n.next_ms - now > 8 * kNewsDay); }
static std::wstring plain(const std::wstring& s) {  // fără semnele de formatare; textul vine din afară, deci scurt și fără caractere ascunse
  std::wstring r; for (size_t i = 0; i < s.size(); ++i) { wchar_t c = s[i]; if (c == L'*' || c == L'`' || c == L'[') continue; if (c == L']') { if (i + 1 < s.size() && s[i + 1] == L'(') if (auto e = s.find(L')', i); e != s.npos) i = e; continue; } if (c < 32 || c == 127 || (c >= 0x200B && c <= 0x200F) || (c >= 0x202A && c <= 0x202E) || (c >= 0x2060 && c <= 0x206F)) continue; r += c; }
  while (!r.empty() && (r.back() == L' ' || r.back() == L';')) r.pop_back(); r.erase(0, r.find_first_not_of(L' ') == r.npos ? r.size() : r.find_first_not_of(L' ')); if (r.size() > 170) { r.resize(170); if (r.back() >= 0xD800 && r.back() <= 0xDBFF) r.pop_back(); while (!r.empty() && r.back() == L' ') r.pop_back(); r += L'…'; } return r;
}
std::optional<Release> read_release(const std::string& body, bool english) {
  auto o = js::object(body); if (!o || js::boolean(*o, L"draft").value_or(false) || js::boolean(*o, L"prerelease").value_or(false)) return {}; auto tag = js::str(*o, L"tag_name").value_or(""); if (tag.starts_with("v")) tag.erase(0, 1); if (!parts(tag)) return {};
  Release r{tag, {}}; if (!js::is(*o, L"body", js::JsonValueType::String)) return r; std::wstring t(o->GetNamedString(L"body")), v(tag.begin(), tag.end()); auto add = [&](const std::wstring& s) { if (auto p = plain(s); !p.empty() && r.points.size() < 3) r.points.push_back(std::move(p)); };
  if (english) { std::wstring h = L"**New in " + v + L":**"; auto a = t.find(h); if (a == t.npos) return r; a += h.size(); auto e = std::min({t.find(L"**", a), t.find(L'\n', a), t.size()}); auto s = t.substr(a, e - a); while (!s.empty() && (s.back() == L' ' || s.back() == L'.' || s.back() == L'\r')) s.pop_back(); for (size_t i = 0; i <= s.size();) { auto q = std::min(s.find(L"; ", i), s.size()); auto x = s.substr(i, q - i); if (auto k = x.find_first_not_of(L' '); k != x.npos) x[k] = wchar_t(std::towupper(x[k])); add(x); i = q + 2; } return r; }
  std::wstring h = L"**Nou în " + v + L"**"; auto a = t.find(h); if (a == t.npos) return r; a = t.find(L'\n', a); while (a != t.npos && t.compare(a + 1, 2, L"- ") == 0) { auto e = t.find(L'\n', a + 1); add(t.substr(a + 3, e == t.npos ? e : e - a - 3)); a = e; } return r;
}
