// SPDX-License-Identifier: GPL-3.0-only
#include "app/news_card.h"
#include "core/strings_ro.h"
static constexpr float kIn = 76, kWide = kNewsW - kIn - 22;
static float tall(Canvas& c, const std::wstring& s, float w, float size, int weight = 500) { float h = 0; TextStyle t{size, 0xFFFFFFFF, weight}; t.wrap = true; c.measure(s, t, w, &h); return h; }
static float lay(Canvas& c, const Theme& t, const Release* r, bool draw) {  // aceeași așezare pentru măsurat și pentru desenat
  auto put = [&](const std::wstring& s, float x, float y, float w, float size, uint32_t col, int weight = 500) { float h = tall(c, s, w, size, weight); if (draw) c.text(s, {x, y, w, h + 4}, {size, col, weight, Align::Left, Align::Left, false, true}); return h; }; float y = 44; if (!r) return y + put(ro::kNewsAskHow, kIn, y, kWide, 13, with_alpha(t.ink, .86f)) + 14;
  y += put(ro::kNewsYours + std::wstring(kVersion, kVersion + sizeof kVersion - 1) + L". " + ro::kNewsHow, kIn, y, kWide, 13, with_alpha(t.ink, .86f)) + 10; for (auto& p : r->points) { if (draw) c.circle({kIn + 3, y + 9}, 2.4f, t.mark); y += put(p, kIn + 14, y, kWide - 14, 13, t.ink) + 6; } return y + 8;
}
float news_height(const Release* r, const Theme& t) { Canvas c(8, 8, 1, t.font); return lay(c, t, r, false) + 48; }
void build_news(Ui& u, const Release* r, const NewsActions& a) {
  auto& t = u.t; auto& c = u.c; c.fill({16, 16, 44, 44}, 13, with_alpha(t.mark, .18f)); c.glyph(r ? 0xE896 : 0xEA8F, {16, 16, 44, 44}, 22, t.mark); u.text(r ? ro::kNewsHead + (L" " + std::wstring(r->version.begin(), r->version.end())) : std::wstring(ro::kNewsQ), {kIn, 14, kNewsW - kIn - (r ? 48 : 16), 26}, 15.5f, 750); float y = lay(c, t, r, true);
  if (!r) { u.button({kIn, y, 170, 32}, ro::kNewsYes, true, a.yes); u.button({kIn + 180, y, 110, 32}, ro::kNewsNo, false, a.no); return; }
  RectF q{kNewsW - 38, 12, 26, 26}; c.glyph(0xE713, q, 13, with_alpha(t.ink, u.hot() ? 1.f : .6f)); u.area(q, ro::kNewsHead, a.setup); u.button({kIn, y, 112, 32}, ro::kNewsGet, true, a.get); u.button({kIn + 120, y, 102, 32}, ro::kNewsMore, false, a.more); u.button({kIn + 230, y, 110, 32}, ro::kLater, false, a.later);
}
