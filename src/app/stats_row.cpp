// SPDX-License-Identifier: GPL-3.0-only
#include "app/stats_row.h"
#include "core/strings_ro.h"
#include <algorithm>
#include <format>
static constexpr float kGapS = 14; static const TextStyle kName{10.5f, 0, 600}, kValue{11.5f, 0, 750};
std::vector<StatCell> stat_cells(const SysInfo& s, bool battery) {
  std::vector<StatCell> v; auto pct = [&](const wchar_t* n, int k) { if (k >= 0) v.push_back({n, std::format(L"{}%", std::min(k, 100)), L"100%", std::min(k, 100), k >= 92}); }; pct(L"CPU", s.cpu); pct(L"GPU", s.gpu); pct(L"RAM", s.mem);
  if (s.disk_all > 0 && s.disk_gb >= 0) v.push_back({ro::kStatDisk, std::format(L"{} GB", s.disk_gb), std::format(L"{} GB", s.disk_gb), int(100 - s.disk_gb * 100 / s.disk_all), s.disk_gb * 100 / s.disk_all < 5}); if (battery && s.battery >= 0) v.push_back({ro::kStatBattery, std::format(L"{}%{}", s.battery, s.charging ? L"+" : L""), L"100%+", s.battery, s.battery <= 20 && !s.charging}); return v; }  // la disc: cât e liber; plusul de la baterie: se încarcă
std::wstring stat_signature(const SysInfo& s, bool b) { std::wstring r; for (auto& c : stat_cells(s, b)) r += c.name + c.value; return r; }
static float cell(Canvas& c, const StatCell& k) { return c.measure(k.name, kName) + 4 + c.measure(k.widest, kValue); }
float stats_width(Canvas& c, const std::vector<StatCell>& v) { float w = v.empty() ? 0 : -kGapS; for (auto& k : v) w += cell(c, k) + kGapS; return w; }
void draw_stats(Canvas& c, RectF r, const std::vector<StatCell>& v, const Theme& t) {
  float x = r.x + (r.w - stats_width(c, v)) / 2; int i = 0; for (auto& k : v) { float w = cell(c, k), n = c.measure(k.name, kName); uint32_t col = k.warn ? t.high : i++ % 2 ? t.second : t.accent; auto a = kName, b = kValue; a.color = with_alpha(t.ink, .78f); b.color = k.warn ? t.high : t.ink; c.text(k.name, {x, r.y, n + 2, r.h - 4}, a); c.text(k.value, {x + n + 4, r.y, w - n + 2, r.h - 4}, b); float y = r.y + r.h - 3.6f; c.fill({x, y, w, 1.8f}, .9f, with_alpha(t.ink, .20f)); if (k.level > 0) c.fill({x, y, std::max(2.f, w * float(k.level) / 100), 1.8f}, .9f, col); x += w + kGapS; } }
