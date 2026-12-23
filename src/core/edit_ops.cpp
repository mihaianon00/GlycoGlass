// SPDX-License-Identifier: GPL-3.0-only
#include "core/edit_ops.h"
#include <algorithm>
#include <cmath>
static int snap(int v, int g) { return g <= 0 ? v : int(std::lround(double(v) / g)) * g; }
RectI move_by(RectI r, int dx, int dy, int g) { r.x = snap(r.x + dx, g); r.y = snap(r.y + dy, g); return r; }
RectI resize(RectI r, int k, int dx, int dy, int mw, int mh, int g) {
  int l = r.x, t = r.y, R = r.x + r.w, b = r.y + r.h; bool left = k == 0 || k == 6 || k == 7, right = k >= 2 && k <= 4, top = k <= 2, bottom = k >= 4 && k <= 6;
  if (left) l = std::min(snap(l + dx, g), R - mw); if (right) R = std::max(snap(R + dx, g), l + mw); if (top) t = std::min(snap(t + dy, g), b - mh); if (bottom) b = std::max(snap(b + dy, g), t + mh);
  return {l, t, R - l, b - t};
}
RectI keep_on_screen(RectI r, RectI s) { r.w = std::min(r.w, s.w); r.h = std::min(r.h, s.h); r.x = std::clamp(r.x, s.x, s.x + s.w - r.w); r.y = std::clamp(r.y, s.y, s.y + s.h - r.h); return r; }
bool can_place(const Widget& w, RectF a, int ignore) {
  constexpr float e = .002f; float least = std::min(.02f, 8.f / float(std::max(1, w.rc.h))); if (a.x < -e || a.y < -e || a.x + a.w > 1 + e || a.y + a.h > 1 + e || a.w < .02f || a.h < least) return false;
  for (size_t i = 0; i < w.pieces.size(); ++i) { auto& b = w.pieces[i].rc; if (int(i) != ignore && a.x + e < b.x + b.w && b.x + e < a.x + a.w && a.y + e < b.y + b.h && b.y + e < a.y + a.h) return false; }
  return true;
}
bool place_piece(Widget& w, PieceKind k, RectF a) { if (!can_place(w, a)) return false; w.pieces.push_back({k, a, {}}); return true; }
bool move_piece(Widget& w, size_t i, RectF a) { if (i >= w.pieces.size() || !can_place(w, a, int(i))) return false; w.pieces[i].rc = a; return true; }
void remove_piece(Widget& w, size_t i) { if (i < w.pieces.size()) w.pieces.erase(w.pieces.begin() + i); }
int find_piece(const Widget& w, PieceKind k) { for (size_t i = 0; i < w.pieces.size(); ++i) if (w.pieces[i].kind == k) return int(i); return -1; }
void add_piece(Widget& w, PieceKind k) {
  bool xmas = k == PieceKind::Christmas || k == PieceKind::MusicBox || k == PieceKind::System || k == PieceKind::Notes || k == PieceKind::Ring || k >= PieceKind::Machine, wide = k == PieceKind::Graph || k == PieceKind::Age || xmas; int px = k == PieceKind::Graph ? 170 : k == PieceKind::Machine || k == PieceKind::PreGame ? 230 : k == PieceKind::Stars ? 170 : k == PieceKind::Unwell ? 84 : xmas ? 104 : k == PieceKind::Value ? 104 : k == PieceKind::Age ? 34 : 64; float pw = wide ? .9f : k == PieceKind::Value ? .5f : std::max(.28f, std::min(.9f, 130.f / float(w.rc.w)));
  float h = float(px) / float(w.rc.h);
  if (h < .94f) for (float y = .03f; y + h <= .98f; y += .01f) for (float x = .05f; x + pw <= .96f; x += .02f) if (place_piece(w, k, {x, y, pw, h})) return;
  int old = w.rc.h, now = old + px + 12; float s = float(old) / float(now); for (auto& p : w.pieces) { p.rc.y *= s; p.rc.h *= s; }
  w.rc.h = now; w.pieces.push_back({k, {.05f, float(old) / float(now), pw, float(px) / float(now)}, {}});
}
std::string new_widget_id(const Settings& s) { for (int i = int(s.widgets.size()) + 1;; ++i) { auto id = "widget " + std::to_string(i); if (std::none_of(s.widgets.begin(), s.widgets.end(), [&](auto& w) { return w.id == id; })) return id; } }
