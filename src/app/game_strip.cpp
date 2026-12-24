// SPDX-License-Identifier: GPL-3.0-only
#include "app/game_strip.h"
#include "app/play_pieces.h"
#include "app/stats_row.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include <algorithm>
#include <format>
struct Bit { std::wstring t; uint32_t col; int weight; float size; bool arrow = false; };
static std::vector<Bit> bits(const Glance& g, const Live& l, const Theme& t, const std::wstring& say, bool stats) {
  std::vector<Bit> v{{g.value, g.none ? 0xFFFFFFFF : g.color, 800, g.none ? 14.f : 20.f, g.trend >= 0}}; if (!g.warn.empty()) v.push_back({g.warn, t.high, 750, 14}); else if (!g.delta.empty()) v.push_back({g.delta, 0xFFFFFFFF, 700, 15}); if (!say.empty()) { v.push_back({say, t.high, 750, 14}); return v; } if (l.play.total() >= 60'000) v.push_back({play_time_text(l.play.total()), 0xFFFFFFE6, 650, 14}); if (l.sys.gpu >= 0 && !stats) v.push_back({std::format(L"video {}%", l.sys.gpu), 0xFFFFFFE6, 650, 14}); return v; }
float strip_height(const Live& l, bool stats) { return kStripH + (stats && !stat_cells(l.sys, true).empty() ? kStatsH - 3 : 0); }
float strip_width(Canvas& c, const Glance& g, const Live& l, const std::wstring& say, bool stats) { Theme t = find_theme("jucatori"); float x = 18; for (auto& b : bits(g, l, t, say, stats)) x += c.measure(b.t, {b.size, 0, b.weight}) + (b.arrow ? 24 : 0) + 22; return std::max(x - 4, stats ? stats_width(c, stat_cells(l.sys, true)) + 28 : 0.f); }
void draw_strip(Canvas& c, const Glance& g, const Live& l, const Theme& t, const std::wstring& say, bool stats) {
  float H = c.h(); auto cells = stats ? stat_cells(l.sys, true) : std::vector<StatCell>(); if (!cells.empty()) H -= kStatsH - 3;
  c.fill({0, 0, c.w(), c.h()}, 8, 0x07090ECC); c.stroke({.5f, .5f, c.w() - 1, c.h() - 1}, 8, 0xFFFFFF2A, 1); c.fill({10, 0, 64, 2.4f}, 1, t.neon ? t.accent : t.mark); float x = 16; if (!cells.empty()) { float all = 0; for (auto& b : bits(g, l, t, say, stats)) all += c.measure(b.t, {b.size, 0, b.weight}) + (b.arrow ? 24 : 0) + 22; x = std::max(x, (c.w() - all + 22) / 2); auto q = t; if (!t.neon) { q.accent = t.mark; q.second = 0x7FC8FFFF; } q.ink = 0xFFFFFFFF; draw_stats(c, {0, H - 3, c.w(), kStatsH}, cells, q); } const float from = x; bool first = true; for (auto& b : bits(g, l, t, say, stats)) { if (!first) c.line({x - 11, 9}, {x - 11, H - 9}, 0xFFFFFF3C, 1); first = false; TextStyle s{b.size, b.col, b.weight}; if (g.struck && x == from) s.strike = true; float w = c.measure(b.t, s); c.text(b.t, {x, 0, w + 4, H - 1}, s); x += w; if (b.arrow) { draw_arrow(c, {x + 14, H / 2}, 17, g.trend, b.col); x += 24; } x += 22; } }
void GameStrip::show(bool on, const Live& l, bool lost) {
  if (!on || !l.snap) { w_.destroy(); sig_.clear(); return; } if (l.now >= until_) say_.clear(); auto t = night(theme_of(set_)); auto g = glance(*l.snap, set_, t, lost, l.hidden, l.now); auto sig = g.value + g.delta + g.warn + say_ + std::to_wstring(g.trend) + (g.struck ? L"x" : L"") + std::format(L"{}/{}/{}", l.play.total() / 60'000, l.sys.gpu / 2, set_.game.corner) + (set_.game.stats ? stat_signature(l.sys, true) : L""); if (sig == sig_ && w_.hwnd()) return; sig_ = sig;
  auto m = monitor_at({0, 0}); float s = scale_at({0, 0}); float w; { Canvas k(4, 4, 1, t.font); w = strip_width(k, g, l, say_, set_.game.stats); } int W = int(w * s), H = int(strip_height(l, set_.game.stats) * s), x = set_.game.corner == 1 ? m.x + int(16 * s) : set_.game.corner == 2 ? m.x + m.w - W - int(16 * s) : m.x + (m.w - W) / 2; if (!w_.hwnd()) w_.create(L"Joc", WS_EX_TOPMOST | WS_EX_NOACTIVATE | WS_EX_TRANSPARENT, {x, m.y, W, H}, nullptr); SetWindowDisplayAffinity(w_.hwnd(), set_.bar.discreet ? WDA_EXCLUDEFROMCAPTURE : WDA_NONE); Canvas c(W, H, s, t.font); draw_strip(c, g, l, t, say_, set_.game.stats); w_.present(c, {x, m.y + int(10 * s)}); w_.show(true);
}
