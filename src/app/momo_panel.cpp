// SPDX-License-Identifier: GPL-3.0-only
#include "app/momo_panel.h"
#include "app/play_pieces.h"
#include "core/strings_ro.h"
std::wstring momo_answer(const MomoPanel& p) { if (p.low) return std::wstring(ro::kMomoLow) + L" " + ro::kMomoLowLine; if (p.unknown) return ro::kMomoDontKnow; return momo_topics()[size_t(std::clamp(p.topic, 0, int(momo_topics().size()) - 1))].say; }
void build_momo(Ui& u, MomoPanel& p) {
  auto& t = u.t; auto& c = u.c; const float L = 28, W = kMomoW - 56; auto& v = momo_topics(); bool worry = p.low || (!p.unknown && v[size_t(p.topic)].adult); draw_monkey(c, {100, 94}, 1.04f, false, !worry); u.button({kMomoW - 28 - 34, 20, 34, 34}, L"×", false, p.close); if (!u.hots.empty()) u.hots.back().name = ro::kCloseWord;
  RectF b{190, 66, W - 162, 168}; uint32_t back = t.bright ? 0xFFFFFFF2 : with_alpha(t.ink, .10f); uint32_t edge = worry ? t.low : with_alpha(t.ink, .20f); float thick = worry ? 2.f : 1.f; c.fill(b, 22, back); c.stroke(b, 22, edge, thick); c.shape("M191.5 122L172 100L191.5 98Z", back); Pt tail[] = {{b.x, b.y + 56}, {b.x - 18, b.y + 34}, {b.x, b.y + 32}}; c.path(tail, edge, thick);
  u.text(p.low ? L"Momo" : p.unknown ? ro::kMomoHm : v[size_t(p.topic)].ask, {190, 22, W - 210, 36}, 21, 800); c.text(momo_answer(p), {b.x + 20, b.y + 12, b.w - 40 - (p.voice ? 44.f : 0.f), b.h - 24}, {17, t.ink, 600, Align::Left, Align::Center, false, true});
  if (p.voice) { RectF q{b.x + b.w - 54, b.y + b.h - 54, 40, 40}; c.fill(q, 20, with_alpha(t.mark, u.hot() ? .34f : .20f)); c.glyph(0xE767, q, 18, t.mark); u.area(q, ro::kMomoRead, [&p] { p.speak(momo_answer(p)); }); }
  auto ask = [&p] { int k = momo_find(p.question); p.low = false; p.unknown = k < 0; if (k >= 0) p.topic = k; p.refresh(); }; u.field({L, 250, W - 142, 66}, ro::kMomoType, p.question, false, ro::kMomoHint, [&p, ask](std::string s) { p.question = s.substr(0, 200); ask(); }); u.on_enter(ask); u.button({L + W - 130, 276, 130, 40}, ro::kAskSend, true, ask);
  int n = int(v.size()) - 1, pages = (n + kMomoPerPage - 1) / kMomoPerPage, from = 1 + p.page * kMomoPerPage; for (int i = 0; i < kMomoPerPage && from + i <= n; ++i) { RectF q{L + float(i % 2) * (W + 12) / 2, 334 + float(i / 2) * 50, (W - 12) / 2, 42}; int k = from + i; u.choice(q, v[size_t(k)].ask, !p.unknown && !p.low && p.topic == k, [&p, k] { p.topic = k; p.unknown = p.low = false; p.refresh(); }); }
  float hw = (W - 12) / 2; u.button({L, 540, hw, 38}, ro::kMomoMore, false, [&p, pages] { p.page = (p.page + 1) % pages; p.refresh(); }); u.button({L + hw + 12, 540, hw, 38}, ro::kMomoAdult, false, p.adult);
  RectF h{L, 592, W, 48}; c.fill(h, 24, u.hot() ? 0xEF5148FF : 0xDB3A33FF); hand_sign(c, {h.x + h.w / 2 - 92, h.y + 24}, 1.05f, 0xFFFFFFFF); u.text(ro::kUnwell, {h.x + h.w / 2 - 68, h.y, 240, h.h}, 17, 800, 0xFFFFFFFF); u.area(h, ro::kUnwell, p.unwell);
}
