// SPDX-License-Identifier: GPL-3.0-only
#include "app/menu.h"
#include "app/glass.h"
#include "app/menu_skin.h"
#include <algorithm>
static constexpr float kRow = 36, kLine = 11, kEdge = 8;
SIZE menu_size(const std::vector<MenuRow>& v, const Theme& t) { Canvas c(8, 8, 1, t.font); auto k = menu_skin(t); float w = 150, h = 2 * kEdge + k.top + k.bottom; for (auto& r : v) { h += r.line ? kLine : kRow; if (!r.line) w = std::max(w, c.measure(r.text, {14, t.ink, 700}) + 86); } return {LONG(std::min(w + 2 * k.side, 380.f)), LONG(h)}; }
void build_menu(Ui& u, const std::vector<MenuRow>& v, std::function<void(size_t)> pick) {
  auto k = menu_skin(u.t); draw_menu_back(u.c, u.t); float y = kEdge + k.top, L = k.side, W = u.c.w() - 2 * k.side; int nth = 0; for (size_t i = 0; i < v.size(); ++i) {
    auto& r = v[i]; if (r.line) { u.c.line({L + 18, y + kLine / 2}, {L + W - 18, y + kLine / 2}, with_alpha(u.t.ink, .18f), 1); y += kLine; continue; } RectF b{L + kEdge, y, W - 2 * kEdge, kRow}; uint32_t col = r.danger ? u.t.low : u.t.ink; RectF g{b.x + 7, b.y, 26, kRow};
    if (r.run && u.hot()) draw_menu_hot(u.c, {b.x, b.y + 1, b.w, b.h - 2}, u.t); if (r.checked) u.c.glyph(0xE73E, g, 15, u.t.mark); else if (r.glyph) draw_menu_glyph(u.c, g, r.glyph, u.t, nth++, col);
    u.text(r.text, {b.x + 42, b.y, b.w - 54, kRow}, r.run ? 14.f : 13.f, r.run ? 550 : 700, r.run ? col : with_alpha(u.t.ink, .8f)); if (r.run) u.area(b, r.text, [pick, i] { pick(i); }); y += kRow; } draw_menu_front(u.c, u.t); }
void open_menu(Panel& p, POINT at, const Theme& t, std::vector<MenuRow> rows, std::function<void()> closed, BarSide side) {
  float s = scale_at(at); auto z = menu_size(rows, t); auto m = monitor_at(at); RectI r{0, 0, int(z.cx * s), int(z.cy * s)}; int gap = int(6 * s); r.x = std::clamp(int(at.x) - r.w / 2, m.x + gap, std::max(m.x + gap, m.x + m.w - r.w - gap)); r.y = at.y - r.h - gap; if (r.y < m.y + gap) r.y = std::min(int(at.y) + gap, m.y + m.h - r.h - gap); if (side != BarSide::Bottom) r = beside(side, at, {r.w, r.h}, m, gap);
  auto v = std::make_shared<std::vector<MenuRow>>(std::move(rows)); Panel* q = &p; auto shut = [q, closed] { auto f = closed; q->close(); if (f) f(); }; Panel::Opt o; o.movable = false; o.light = true;
  auto k = menu_skin(t); p.open(L"", r, s, t, k.glass ? panel_glass(r, k.radius, t, s) : std::vector<uint32_t>(), [v, q, closed](Ui& u) { build_menu(u, *v, [v, q, closed](size_t i) { auto f = (*v)[i].run; auto c = closed; q->close(); if (c) c(); f(); }); }, shut, o);
}
