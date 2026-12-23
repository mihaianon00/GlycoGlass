// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/bar_view.h"
#include "app/glass.h"
#include "core/demo.h"
#include "core/trend.h"
#include <fstream>
using enum BarSide;
TEST(side_icons_grow_towards_the_middle) {  // y = 0 în așezare e marginea dinspre mijlocul ecranului
  RectF icon{100, -11, 66, 66}; CHECK((on_side(Bottom, icon) == icon)); auto t = on_side(Top, icon); CHECK(t.x == 100 && t.y == kBarH + 11 - 66 && t.w == 66); auto l = on_side(Left, icon); CHECK(l.y == 100 && l.x == kBarH + 11 - 66); auto r = on_side(Right, icon); CHECK(r.y == 100 && r.x == -11);
  RectF piece{10, 0, 152, kBarH}; auto p = on_side(Left, piece); CHECK((p == RectF{0, 10, kBarH, 152})); }
TEST(side_window_opens_next_to_the_bar) {
  RectI m{0, 0, 1000, 800}; SIZE z{300, 200}; auto b = beside(Bottom, {500, 700}, z, m, 10); CHECK((b == RectI{350, 490, 300, 200})); auto t = beside(Top, {500, 90}, z, m, 10); CHECK((t == RectI{350, 100, 300, 200})); auto l = beside(Left, {80, 400}, z, m, 10); CHECK((l == RectI{90, 300, 300, 200})); auto r = beside(Right, {920, 400}, z, m, 10); CHECK((r == RectI{610, 300, 300, 200}));
  for (auto s : {Bottom, Top, Left, Right}) for (POINT p : {POINT{0, 0}, POINT{999, 799}, POINT{-50, 900}}) { auto q = beside(s, p, z, m, 10); CHECK(q.x >= 0 && q.y >= 0 && q.x + q.w <= 1000 && q.y + q.h <= 800); } }
TEST(side_room_left_for_windows) { RectI m{0, 0, 1000, 800}; CHECK((without_bar(Bottom, m, 80) == RectI{0, 0, 1000, 720})); CHECK((without_bar(Top, m, 80) == RectI{0, 80, 1000, 720})); CHECK((without_bar(Left, m, 80) == RectI{80, 0, 920, 800})); CHECK((without_bar(Right, m, 80) == RectI{0, 0, 920, 800})); CHECK((overlap({0, 0, 100, 100}, {50, 20, 200, 30}) == RectI{50, 20, 50, 30})); }
TEST(side_gap_is_kept) { BarIn i; i.apps = 5; i.gap = 16; auto o = layout_bar(i); CHECK(approx(o.icons[1].x - o.icons[0].x, 62, .01)); i.apps = 40; o = layout_bar(i); CHECK(o.x1 - o.x0 <= 1536 - 24 + .6f); }
TEST(side_pieces_are_short_when_the_bar_stands) { Snapshot s; Live l; l.snap = &s; l.now = 1; Settings set; auto flat = plan_bar(set, {}, l, 1536); set.bar.side = Left; auto up = plan_bar(set, {}, l, 960); CHECK(flat.left == up.left); CHECK(up.in.left[0] < flat.in.left[0]); CHECK(up.in.screen == 960); auto o = layout_bar(up.in); CHECK(o.x1 <= 960); CHECK(o.left[0].w > 0); }
TEST(side_settings_kept_and_repaired) {
  TmpDir q; Settings s; s.widgets = default_layout(Therapy::Pens); s.bar.side = Right; s.bar.gap = 14; CHECK(save_settings(q.p, s)); auto b = load_settings(q.p).bar; CHECK(b.side == Right && b.gap == 14); TmpDir r; std::ofstream(r.p / "settings.json") << R"({"version":1,"bar":{"side":9,"gap":500}})"; auto c = load_settings(r.p).bar; CHECK(c.side == Bottom); CHECK(c.gap <= 20); }
TEST(side_pictures) {
  constexpr int64_t N = 1'798'000'000'000; auto r = demo_fetch("steady", N, N - 86'400'000, N); Snapshot n; n.last24h = r.readings; n.extras = r.extras; n.source = r.status; n.delta = delta5(n.last24h); Live l; l.snap = &n; l.now = N; l.sys = {82, 18, 46, 40, false, false, true, true, 181, 512, L"Acasă"}; l.media.any = l.media.playing = true; l.timer.toggle(N - at(6)); wchar_t d[300]; bool save = GetEnvironmentVariableW(L"DL_SHOTS", d, 300) > 0; auto th = find_theme("");
  for (auto side : {Left, Right, Top}) { Settings set; set.bar.side = side; set.bar.left.push_back(BarItem::Timer); std::vector<BarApp> apps(3); for (auto& a : apps) { a.name = L"Program"; a.target = L"p"; a.pinned = true; a.windows = {HWND(1)}; } bool t = tall(side); auto p = plan_bar(set, apps, l, t ? 960.f : 1536.f); auto o = layout_bar(p.in); int W = t ? 160 : 3072, H = t ? 1920 : 160; Canvas c(W, H, 2, th.font); c.fill({0, 0, c.w(), c.h()}, 0, 0x10253CFF); draw_bar(c, {t ? 8.f : 0.f, t ? 0.f : 8.f}, p, o, apps, {}, l, set, th, {}); auto v = c.pixels(); CHECK(!v.empty()); if (save) save_png(std::filesystem::path(d) / (side == Left ? "bara-stanga.png" : side == Right ? "bara-dreapta.png" : "bara-sus.png"), v, W, H); }
}
