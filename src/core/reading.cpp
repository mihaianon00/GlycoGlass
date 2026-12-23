// SPDX-License-Identifier: GPL-3.0-only
#include "core/reading.h"
#include "core/language.h"
#include "core/json.h"
#include <algorithm>
#include <cmath>
#include <format>

static Trend trend_of(const std::string& s) {
  static const char* n[] = {"DoubleUp", "SingleUp", "FortyFiveUp", "Flat", "FortyFiveDown", "SingleDown", "DoubleDown"};
  for (int i = 0; i < 7; ++i) if (s == n[i]) return Trend(i);
  return Trend::Unknown;
}
std::vector<Reading> parse_sgv(std::string_view json) {
  std::vector<Reading> r;
  auto a = js::array(json);
  if (!a) return r;
  r.reserve(a->Size());
  for (auto const& v : *a) {
    if (v.ValueType() != js::JsonValueType::Object) continue;
    auto o = v.GetObject();
    auto t = js::num(o, L"date"), g = js::num(o, L"sgv");
    // 1-12 sunt coduri de eroare ale senzorului; 13-39 se păstrează, ca o valoare foarte mică să nu se piardă
    if (!t || !g || !(*t > 0 && *t < 9e15) || !(*g >= 13 && *g <= 600)) continue;
    r.push_back({int64_t(*t), int(std::lround(*g)), trend_of(js::str(o, L"direction").value_or(""))});
  }
  std::stable_sort(r.begin(), r.end(), [](auto& x, auto& y) { return x.t_ms < y.t_ms; });
  r.erase(std::unique(r.begin(), r.end(), [](auto& x, auto& y) { return x.t_ms == y.t_ms; }), r.end());
  return r;
}
std::wstring format_value(int mgdl, bool mmol) {
  if (!mmol) return std::to_wstring(mgdl);
  auto s = std::format(L"{:.1f}", mgdl / kMgPerMmol);
  std::replace(s.begin(), s.end(), L'.', decimal_sign());
  return s;
}
