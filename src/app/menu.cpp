// SPDX-License-Identifier: GPL-3.0-only
#include "app/menu.h"
#include "app/glass.h"
#include <algorithm>
static constexpr float kRow = 36, kLine = 11, kEdge = 8;
SIZE menu_size(const std::vector<MenuRow>& v, const Theme& t) { Canvas c(8, 8, 1, t.font); float w = 150, h = 2 * kEdge; for (auto& r : v) { h += r.line ? kLine : kRow; if (!r.line) w = std::max(w, c.measure(r.text, {14, t.ink, 700}) + 76); } return {LONG(std::min(w, 380.f)), LONG(h)}; }
void build_menu(Ui& u, const std::vector<MenuRow>& v, std::function<void(size_t)> pick) {
  float y = kEdge, W = u.c.w(); for (size_t i = 0; i < v.size(); ++i) {
    auto& r = v[i]; if (r.line) { u.c.line({18, y + kLine / 2}, {W - 18, y + kLine / 2}, with_alpha(u.t.ink, .18f), 1); y += kLine; continue; } RectF b{kEdge, y, W - 2 * kEdge, kRow}; uint32_t col = r.danger ? u.t.low : u.t.ink;
    if (r.run && u.hot()) u.c.fill(b, 11, with_alpha(u.t.ink, .14f)); if (r.checked) u.c.glyph(0xE73E, {b.x + 8, b.y, 22, kRow}, 14, u.t.ok); else if (r.glyph) u.c.glyph(r.glyph, {b.x + 8, b.y, 22, kRow}, 15, with_alpha(col, .9f));
    u.text(r.text, {b.x + 40, b.y, b.w - 52, kRow}, r.run ? 14.f : 13.f, r.run ? 500 : 700, r.run ? col : with_alpha(u.t.ink, .8f)); if (r.run) u.area(b, r.text, [pick, i] { pick(i); }); y += kRow; } }
void open_menu(Panel& p, POINT at, const Theme& t, std::vector<MenuRow> rows, std::function<void()> closed, BarSide side) {
  float s = scale_at(at); auto z = menu_size(rows, t); auto m = monitor_at(at); RectI r{0, 0, int(z.cx * s), int(z.cy * s)}; int gap = int(6 * s); r.x = std::clamp(int(at.x) - r.w / 2, m.x + gap, std::max(m.x + gap, m.x + m.w - r.w - gap)); r.y = at.y - r.h - gap; if (r.y < m.y + gap) r.y = std::min(int(at.y) + gap, m.y + m.h - r.h - gap); if (side != BarSide::Bottom) r = beside(side, at, {r.w, r.h}, m, gap);
  auto v = std::make_shared<std::vector<MenuRow>>(std::move(rows)); Panel* q = &p; auto shut = [q, closed] { auto f = closed; q->close(); if (f) f(); }; Panel::Opt o; o.movable = false; o.light = true;
  p.open(L"", r, s, t, panel_glass(r, 18, t, s), [v, q, closed](Ui& u) { build_menu(u, *v, [v, q, closed](size_t i) { auto f = (*v)[i].run; auto c = closed; q->close(); if (c) c(); f(); }); }, shut, o);
}
