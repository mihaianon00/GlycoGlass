// SPDX-License-Identifier: GPL-3.0-only
#include "app/bar_layout.h"
#include <algorithm>
#include <cmath>
static constexpr float kLine = 9, kEdge = 12;
static float sum(const std::vector<float>& v) { float s = 0; for (float x : v) if (x > 0) s += x + kBarGap; return s; }
static float tray_width(const BarIn& in, float icon, float gap) { return in.apps ? 2 * kPad + in.apps * icon + (in.apps - 1) * gap + (in.gap_after >= 0 && in.gap_after < in.apps - 1 ? kLine : 0) : 0; }
BarOut layout_bar(const BarIn& in) {
  auto L = in.left, R = in.right; auto under = [&](size_t i) { return i > 0 && i < in.under.size() && in.under[i]; }; for (size_t i = 0; i < L.size(); ++i) if (under(i)) { L[i - 1] = std::max(L[i - 1], L[i]); L[i] = 0; } float icon = in.icon, gap = in.gap, room = in.screen - 2 * kEdge; auto total = [&] { return std::max(0.f, sum(L) + sum(R) + tray_width(in, icon, gap) + (in.apps ? 0 : -kBarGap)); };
  // 1. iconițe mai mici, până la 34; 2. scot ce nu e despre diabet (ceasul și bateria sunt și în notch); 3. iconițe până la 30; 4. scot media zilei; 5. iconițe până la 26; 6. scot restul, afară de glicemie; 7. iconițe oricât de mici
  auto shrink = [&](float least) { while (total() > room && icon > least) { icon = std::max(least, icon - 1); gap = std::min(in.gap, std::max(3.f, icon * in.gap / 46)); } }; shrink(std::min(in.icon, 34.f));
  auto drop = [&](int least) { while (total() > room) { int best = least; float* out = nullptr; for (size_t i = 0; i < L.size(); ++i) if (L[i] > 0 && in.left_rank[i] > best) { best = in.left_rank[i]; out = &L[i]; } for (size_t i = 0; i < R.size(); ++i) if (R[i] > 0 && in.right_rank[i] >= best && in.right_rank[i] > least) { best = in.right_rank[i]; out = &R[i]; } if (!out) break; *out = 0; } }; drop(6); shrink(std::min(in.icon, 30.f)); drop(5); shrink(std::min(in.icon, 26.f)); drop(0); shrink(8);
  BarOut o; o.icon = icon; float x = (in.screen - total()) / 2, tw = tray_width(in, icon, gap), tx = x + sum(L);
  std::vector<float> size(in.apps, icon); float grow = 0;
  if (in.zoom > 0 && in.mouse >= 0) for (int i = 0; i < in.apps; ++i) { float c = tx + kPad + i * (icon + gap) + icon / 2 + (in.gap_after >= 0 && i > in.gap_after ? kLine : 0), d = std::fabs(in.mouse - c) / (icon + gap); if (d < 2.5f) { float k = std::cos(d / 2.5f * 1.5707963f); size[i] = icon * (1 + .42f * k * k * in.zoom); grow += size[i] - icon; } }
  float before = grow && tw > 0 ? grow * std::clamp((in.mouse - tx - kPad) / (tw - 2 * kPad), 0.f, 1.f) : 0;  // crește în ambele părți, ca iconița de sub mouse să rămână sub mouse
  x -= before; o.x0 = x; for (size_t i = 0; i < L.size(); ++i) { float w = L[i]; if (under(i)) { auto& up = o.left.back(); if (up.w > 0) up.h = kBarH / 2; o.left.push_back({up.x, kBarH / 2, up.w, up.w > 0 ? kBarH / 2 : kBarH}); continue; } o.left.push_back({x, 0, std::max(0.f, w), kBarH}); if (w > 0) x += w + kBarGap; }
  if (in.apps) { o.tray = {x, 0, tw + grow, kBarH}; float ix = x + kPad, base = (kBarH + icon) / 2; for (int i = 0; i < in.apps; ++i) { o.icons.push_back({ix, base - size[i], size[i], size[i]}); ix += size[i] + gap + (i == in.gap_after ? kLine : 0); } x += tw + grow + kBarGap; }
  for (float w : R) { o.right.push_back({x, 0, std::max(0.f, w), kBarH}); if (w > 0) x += w + kBarGap; } o.x1 = std::max(o.x0, x - kBarGap); return o;
}
bool crowded(const BarIn& in) { auto i = in; i.mouse = -1; i.zoom = 0; return layout_bar(i).icon < std::min(in.icon, 34.f) - .01f; }
RectF on_side(BarSide s, RectF r) { switch (s) { case BarSide::Top: return {r.x, kBarH - r.y - r.h, r.w, r.h}; case BarSide::Left: return {kBarH - r.y - r.h, r.x, r.h, r.w}; case BarSide::Right: return {r.y, r.x, r.h, r.w}; default: return r; } }
RectI beside(BarSide s, POINT p, SIZE z, RectI m, int gap) {
  RectI r{int(p.x) - int(z.cx) / 2, int(p.y) - int(z.cy) / 2, int(z.cx), int(z.cy)}; if (s == BarSide::Bottom) r.y = p.y - z.cy - gap; else if (s == BarSide::Top) r.y = p.y + gap; else if (s == BarSide::Left) r.x = p.x + gap; else r.x = p.x - z.cx - gap;
  int e = std::max(0, std::min(m.w, m.h) / 150); r.x = std::max(m.x + e, std::min(r.x, m.x + m.w - r.w - e)); r.y = std::max(m.y + e, std::min(r.y, m.y + m.h - r.h - e)); return r;
}
RectI without_bar(BarSide s, RectI r, int px) { if (tall(s)) { r.w -= px; if (s == BarSide::Left) r.x += px; } else { r.h -= px; if (s == BarSide::Top) r.y += px; } return r; }
RectI overlap(RectI a, RectI b) { int x = std::max(a.x, b.x), y = std::max(a.y, b.y); return {x, y, std::max(0, std::min(a.x + a.w, b.x + b.w) - x), std::max(0, std::min(a.y + a.h, b.y + b.h) - y)}; }
int icon_at(const BarOut& o, float x) { for (size_t i = 0; i < o.icons.size(); ++i) { auto& r = o.icons[i]; float g = i + 1 < o.icons.size() ? (o.icons[i + 1].x - r.x - r.w) / 2 : kPad / 2; float l = i ? (r.x - o.icons[i - 1].x - o.icons[i - 1].w) / 2 : kPad / 2; if (x >= r.x - l && x < r.x + r.w + g) return int(i); } return -1; }
