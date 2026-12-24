// SPDX-License-Identifier: GPL-3.0-only
#include "app/guide_panel.h"
#include "app/icon_tile.h"
#include "core/news.h"
#include "core/strings_ro.h"
static TextStyle wrapped(float size, uint32_t col, int weight = 500, Align v = Align::Left) { return {size, col, weight, Align::Left, v, false, true}; }
static void closer(Ui& u, float W, const std::function<void()>& f) { u.button({W - 28 - 34, 22, 34, 34}, L"×", false, f); u.hots.back().name = ro::kCloseWord; }
float draw_steps(Canvas& c, const Theme& t, const std::wstring& s, RectF r, bool draw) {
  float y = r.y; for (size_t i = 0; i <= s.size();) {
    auto e = std::min(s.find(L'\n', i), s.size()); auto line = s.substr(i, e - i); i = e + 1; bool step = line.size() > 3 && line[0] >= L'1' && line[0] <= L'9' && line[1] == L'.' && line[2] == L' '; float in = step ? 38.f : 0.f; auto say = step ? line.substr(3) : line; float h = 0; c.measure(say, wrapped(15.5f, t.ink), r.w - in, &h);
    if (draw) { if (step) { c.circle({r.x + 13, y + 11.5f}, 13, with_alpha(t.mark, .20f)); c.text(line.substr(0, 1), {r.x, y - 1.5f, 26, 26}, {14, t.mark, 800, Align::Center}); } c.text(say, {r.x + in, y, r.w - in, h + 6}, wrapped(15.5f, t.ink)); } y += std::max(h, step ? 24.f : 0.f) + 11; }
  return y - r.y - 11;
}
const wchar_t* guide_show_word(GuidePlace p) { return p == GuidePlace::ToWindows ? ro::kToWindows : p == GuidePlace::Issues ? ro::kGuidePage : ro::kGuideShow; }
void build_guide(Ui& u, GuidePanel& p) {
  auto& t = u.t; auto& c = u.c; auto soft = with_alpha(t.ink, .80f); const float L = 28, W = kGuideW - 56; auto& v = guide_cards(); p.card = std::clamp(p.card, 0, int(v.size()) - 1); auto found = guide_find(p.question); const bool search = !p.question.empty(), none = search && found.empty();
  c.fill({L, 20, 48, 48}, 14, with_alpha(t.mark, .18f)); c.glyph(0xE897, {L, 20, 48, 48}, 25, t.mark); u.text(ro::kGuideWord, {L + 62, 14, 300, 34}, 24, 800); u.text(ro::kGuideSub, {L + 62, 46, 400, 22}, 13.5f, 500, soft); closer(u, kGuideW, p.close);
  u.field({500, 6, 300, 66}, ro::kGuideFind, p.question, false, ro::kGuideHint, [&p](std::string s) { p.question = s.substr(0, 80); auto f = guide_find(p.question); if (!f.empty()) p.card = f[0]; p.refresh(); }); u.on_enter([&p] { p.refresh(); });
  float cw = (W - 3 * 8) / 4; for (int g = 0; g < kGuideGroups; ++g) u.choice({L + float(g % 4) * (cw + 8), 88 + float(g / 4) * 40, cw, 34}, guide_group(g), !search && v[size_t(p.card)].group == g, [&p, &v, g] { p.question.clear(); for (size_t i = 0; i < v.size(); ++i) if (v[i].group == g) { p.card = int(i); break; } p.refresh(); });
  std::vector<int> list; if (search) list = found; else for (size_t i = 0; i < v.size(); ++i) if (v[i].group == v[size_t(p.card)].group) list.push_back(int(i)); if (list.size() > 6) list.resize(6);
  const float qw = 300, top = 178; float y = top; for (int i : list) { bool on = i == p.card; RectF q{L, y, qw, 64}; c.fill(q, 15, on ? with_alpha(t.mark, .18f) : with_alpha(t.ink, u.hot() ? .14f : .08f)); c.stroke(q, 15, on ? t.mark : with_alpha(t.ink, .12f), on ? 1.8f : 1.f); c.text(v[size_t(i)].ask, {q.x + 16, q.y, q.w - 30, q.h}, wrapped(14.5f, t.ink, on ? 700 : 600, Align::Center)); u.area(q, v[size_t(i)].ask, [&p, i] { p.card = i; p.refresh(); }); y += 71; }
  RectF b{L + qw + 16, top, W - qw - 16, 419}; c.fill(b, 20, t.bright ? 0xFFFFFFD8 : with_alpha(t.ink, .08f)); c.stroke(b, 20, with_alpha(t.ink, .12f), 1); if (none) { c.text(ro::kGuideNone, {b.x + 24, b.y + 24, b.w - 48, 120}, wrapped(16, t.ink, 600)); }
  else { auto& k = v[size_t(p.card)]; float h = 0; auto head = wrapped(19, t.ink, 750); c.measure(k.ask, head, b.w - 48, &h); c.text(k.ask, {b.x + 24, b.y + 18, b.w - 48, h + 4}, head); draw_steps(c, t, k.say, {b.x + 24, b.y + 18 + h + 14, kGuideText, 300}); if (k.place != GuidePlace::None) u.button({b.x + 24, b.y + b.h - 54, 190, 38}, guide_show_word(k.place), true, [&p, at = k.place] { p.show(at); }); }
  u.button({b.x + b.w - 194, b.y + b.h - 54, 170, 38}, ro::kAboutProgram, false, p.about);
}
static void cards(Ui& u, const std::vector<AboutLine>& v, float y, int cols, float h, float gap, wchar_t g, uint32_t col) {
  const float L = 28, W = kAboutW - 56, w = (W - float(cols - 1) * 10) / float(cols); for (size_t i = 0; i < v.size(); ++i) { RectF r{L + float(int(i) % cols) * (w + 10), y + float(int(i) / cols) * (h + gap), w, h}; u.c.fill(r, 14, with_alpha(u.t.ink, .075f)); u.c.stroke(r, 14, with_alpha(u.t.ink, .10f), 1); u.c.glyph(g, {r.x + 12, r.y + 7, 24, 24}, 15, col); u.text(v[i].head, {r.x + 44, r.y + 7, r.w - 56, 24}, 15, 700); u.c.text(v[i].line, {r.x + 44, r.y + 30, r.w - 56, r.h - 31}, wrapped(13, with_alpha(u.t.ink, .86f))); }
}
void build_about(Ui& u, AboutPanel& p) {
  auto& t = u.t; auto& c = u.c; auto soft = with_alpha(t.ink, .84f); const float L = 28, W = kAboutW - 56; std::wstring ver(kVersion, kVersion + sizeof kVersion - 1); draw_icon(c, own_icon("hud"), {L, 16, 60, 60}); u.text(L"GlycoGlass", {L + 76, 16, 400, 34}, 25, 800); u.text(ro::kAboutVersion + ver + L" · " + ro::kAboutFree, {L + 76, 49, 560, 22}, 13.5f, 550, soft); closer(u, kAboutW, p.close);
  float cw = (W - 3 * 8) / 4; for (int i = 0; i < 4; ++i) u.choice({L + float(i) * (cw + 8), 90, cw, 34}, ro::kAboutTabs[i], p.tab == i, [&p, i] { p.tab = i; p.refresh(); }); const float y = 138;
  if (p.tab == 1) cards(u, about_does(), y, 2, 75, 7, 0xE73E, t.mark); else if (p.tab == 2) cards(u, about_limits(), y, 2, 92, 10, 0xE7BA, t.high);
  else if (p.tab == 3) { cards(u, about_rights(), y, 1, 70, 5, 0xE8D7, t.mark); float bw = (W - 16) / 3, by = y + 5 * 75 + 2; u.button({L, by, bw, 34}, ro::kAboutLicence, true, [&p] { p.link(kLicencePage); }); u.button({L + bw + 8, by, bw, 34}, ro::kAboutPrivacy, false, [&p] { p.link(kPrivacyPage); }); u.button({L + 2 * (bw + 8), by, bw, 34}, ro::kDataHead, false, p.data); }
  else { c.text(ro::kAboutWhat, {L, y, W, 66}, wrapped(15, t.ink)); RectF b{L, y + 72, W, 6 * 43.f}; c.fill(b, 14, with_alpha(t.ink, .075f)); c.stroke(b, 14, with_alpha(t.ink, .10f), 1); for (int i = 0; i < 6; ++i) { float q = b.y + float(i) * 43; if (i) c.line({b.x + 16, q}, {b.x + b.w - 16, q}, with_alpha(t.ink, .10f), 1); u.text(ro::kAboutRows[i][0], {b.x + 18, q, 180, 43}, 14, 700); c.text(i ? std::wstring(ro::kAboutRows[i][1]) : ver, {b.x + 206, q, b.w - 222, 43}, wrapped(13.5f, soft, 550, Align::Center)); }
    float bw = (W - 16) / 3, by = b.y + b.h + 14; u.button({L, by, bw, 38}, ro::kAboutGuide, true, p.guide); u.button({L + bw + 8, by, bw, 38}, ro::kAboutHome, false, [&p] { p.link(kHomePage); }); u.button({L + 2 * (bw + 8), by, bw, 38}, ro::kNewsMore, false, [&p] { p.link(kNewsPage); }); }
  RectF n{L, 562, W, 58}; c.fill(n, 14, with_alpha(t.high, .13f)); c.stroke(n, 14, with_alpha(t.high, .80f), 1.3f); c.text(ro::kAboutWarn, {n.x + 18, n.y, n.w - 230, n.h}, wrapped(13.5f, t.ink, 600, Align::Center)); u.button({n.x + n.w - 194, n.y + 11, 180, 36}, ro::kAboutTerms, false, p.terms);
}
