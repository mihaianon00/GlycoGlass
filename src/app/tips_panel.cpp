// SPDX-License-Identifier: GPL-3.0-only
#include "app/tips_panel.h"
#include "app/play_pieces.h"
#include "core/strings_ro.h"
#include <format>
void draw_tip(Canvas& c, Tip t, Pt m, float z, uint32_t col) {  // tălpile, stiloul și bomboana sunt desenate de noi
  c.push(m, z / 24);
  if (t == Tip::Feet) for (int k : {-1, 1}) { float x = float(k) * 5.6f, y = k < 0 ? 1.5f : -1.5f; c.ellipse({x, y + 1}, 3.5f, 5.2f, col); c.ellipse({x - float(k) * .6f, y + 8}, 2.6f, 3.2f, col); for (int i = 0; i < 4; ++i) c.circle({x - float(k) * (3.f - float(i) * 2.1f), y - 6.6f + float(i) * .9f}, 1.35f - float(i) * .16f, col); }
  else if (t == Tip::Site) { c.push({0, 0}, 1, 45); c.stroke({-3.6f, -9, 7.2f, 13}, 2.4f, col, 1.7f); c.fill({-1.7f, -4, 3.4f, 6.5f}, 1, col); c.line({0, 4.4f}, {0, 11}, col, 1.7f); c.line({-3.2f, -11.4f}, {3.2f, -11.4f}, col, 1.8f); c.pop(); }
  else if (t == Tip::Sweet) { c.circle({0, 0}, 5.6f, col); c.shape("M-6.200 0L-11.500 -4.600V4.600Z", col); c.shape("M6.200 0L11.500 -4.600V4.600Z", col); }
  else { static const wchar_t v[kTips] = {0xEB42, 0xE805, 0, 0, 0, 0xE708, 0xE787, 0xEB51}; c.glyph(v[int(t)], {-14, -14, 28, 28}, 22, col); }
  c.pop();
}
std::wstring tip_when(Tip t, const TipSettings& s) { switch (t) { case Tip::Water: return fill(ro::kTipWater, std::to_wstring(s.water_h)); case Tip::Move: return fill(ro::kTipMove, std::to_wstring(s.sit_min)); default: return ro::kTipWhen[int(t)]; } }
void build_tips(Ui& u, const Settings& set, const TipsPanel& p) {
  auto& s = set.tips; auto& t = u.t; auto& c = u.c; const float L = 28, W = kTipsW - 56; auto soft = with_alpha(t.ink, .78f); auto ch = [&p](auto f) { p.change([f](Settings& x) { f(x.tips); }); }; u.text(ro::kTipsHead, {L, 18, 400, 36}, 23, 800); u.button({L + W - 100, 20, 100, 34}, ro::kDone, true, p.close); c.text(ro::kTipsSub, {L, 56, W, 42}, {13.5f, soft, 500, Align::Left, Align::Left, false, true});
  RectF m{L, 104, W, 48}; c.fill(m, 14, with_alpha(s.on ? t.ok : t.ink, s.on ? .16f : .08f)); c.stroke(m, 14, s.on ? t.ok : with_alpha(t.ink, .14f), s.on ? 1.8f : 1.f); u.toggle({m.x + 18, m.y, m.w - 36, m.h}, ro::kTipsOn, s.on, [ch, id = p.theme](bool v) { ch([v, id](TipSettings& x) { x.on = v; if (v && !x.which) x.which = recommended_tips(id); }); });
  RectF b{L, 164, W, 40.f * kTips}; c.fill(b, 14, with_alpha(t.ink, .07f)); c.stroke(b, 14, with_alpha(t.ink, .10f), 1); for (int i = 0; i < kTips; ++i) { float y = b.y + float(i) * 40; bool on = (s.which >> i & 1) != 0; if (i) c.line({b.x + 16, y}, {b.x + b.w - 16, y}, with_alpha(t.ink, .09f), 1); draw_tip(c, Tip(i), {b.x + 26, y + 20}, 18, on && s.on ? t.ok : soft); u.text(tip_when(Tip(i), s), {b.x + 262, y, b.w - 330, 40}, 12.5f, 500, soft); u.toggle({b.x + 48, y + 1, b.w - 64, 38}, ro::kTipNames[i], on, [ch, i](bool v) { ch([v, i](TipSettings& x) { x.which = v ? x.which | 1u << i : x.which & ~(1u << i); }); }); }
  float y = b.y + b.h + 10, hw = (W - 24) / 2; u.slider({L, y, hw, 46}, ro::kTipWaterEvery, std::format(L"{} h", s.water_h), s.water_h, 1, 4, 1, [ch](double v, bool) { ch([v](TipSettings& x) { x.water_h = int(v); }); }); u.slider({L + hw + 24, y, hw, 46}, ro::kTipSitFor, std::format(L"{} min", s.sit_min), s.sit_min, 30, 90, 5, [ch](double v, bool) { ch([v](TipSettings& x) { x.sit_min = int(v); }); });
  y += 50; u.slider({L, y, hw, 46}, ro::kTipFrom, std::format(L"{}:00", s.from), s.from, 6, 12, 1, [ch](double v, bool) { ch([v](TipSettings& x) { x.from = int(v); }); }); u.slider({L + hw + 24, y, hw, 46}, ro::kTipTo, std::format(L"{}:00", s.to), s.to, 17, 23, 1, [ch](double v, bool) { ch([v](TipSettings& x) { x.to = int(v); }); });
  y += 56; u.button({L, y, hw, 36}, ro::kTipsBest, false, [ch, id = p.theme] { ch([id](TipSettings& x) { x.which = recommended_tips(id); x.on = true; }); }); u.button({L + hw + 24, y, hw, 36}, ro::kTipsTry, false, p.try_one); y += 44;
  auto as = [&p](auto f) { p.change([f](Settings& x) { f(x.assistant); }); }; u.toggle({L, y, hw, 34}, ro::kIrisOn, set.assistant.iris, [as](bool v) { as([v](AssistantSettings& a) { a.iris = v; }); }); u.toggle({L + hw + 24, y, hw, 34}, ro::kMomoOn, set.assistant.momo, [as](bool v) { as([v](AssistantSettings& a) { a.momo = v; }); }); u.text(ro::kTipsSource, {L, kTipsH - 30, W, 20}, 12, 500, with_alpha(t.ink, .62f));
}
void build_tip(Ui& u, Tip k, TipTone tone, const TipActions& a) {
  auto& t = u.t; auto& c = u.c; auto x = tip_text(k, tone); float in = tone == TipTone::Kid ? 86.f : 74.f; if (tone == TipTone::Kid) draw_monkey(c, {42, 42}, .40f, false); else { c.fill({16, 18, 44, 44}, 13, with_alpha(t.ok, .18f)); draw_tip(c, k, {38, 40}, 24, t.ok); }
  u.text(x.head, {in, 10, kTipW - in - 48, 26}, 15.5f, 750); c.text(x.line, {in, 36, kTipW - in - 20, 38}, {13, with_alpha(t.ink, .84f), 500, Align::Left, Align::Left, false, true}); { RectF q{kTipW - 38, 10, 26, 26}; c.glyph(0xE713, q, 13, with_alpha(t.ink, u.hot() ? 1.f : .6f)); u.area(q, ro::kTipsHead, a.setup); }
  u.button({in, 78, 120, 28}, ro::kTipDone, true, a.done); u.button({in + 130, 78, 140, 28}, ro::kLater, false, a.later);
}
void build_carol(Ui& u, std::function<void()> stop, std::function<void()> never) {
  auto& t = u.t; auto& c = u.c; c.fill({16, 14, 40, 40}, 12, with_alpha(t.ok, .18f)); c.glyph(0xEC4F, {16, 14, 40, 40}, 20, t.ok); u.text(ro::kSong, {68, 11, kCarolW - 84, 24}, 15.5f, 750); u.text(ro::kCarolSub, {68, 34, kCarolW - 84, 20}, 12.5f, 500, with_alpha(t.ink, .82f)); u.button({16, 64, 152, 30}, ro::kCarolStop, true, std::move(stop)); u.button({178, 64, 166, 30}, ro::kCarolNever, false, std::move(never));
}
