// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "app/bar_layout.h"
static BarIn in(int apps = 10) { BarIn i; i.left = {152, 104, 92}; i.left_rank = {0, 3, 4}; i.right = {146, 124, 100}; i.right_rank = {9, 12, 7}; i.apps = apps; return i; }
static float width(const BarOut& o) { return o.x1 - o.x0; }
static bool apart(const std::vector<RectF>& v, float gap) { for (size_t i = 1; i < v.size(); ++i) if (v[i].w > 0 && v[i - 1].w > 0 && v[i].x + .01f < v[i - 1].x + v[i - 1].w + gap) return false; return true; }
TEST(bar_centered_and_ordered) { auto o = layout_bar(in()); CHECK(approx(o.x0, 1536 - o.x1, .6)); CHECK(o.icons.size() == 10); CHECK(o.icons[0].w == 46); CHECK(approx(o.icons[1].x - o.icons[0].x, 54, .01)); CHECK(o.left[0].x == o.x0); CHECK(approx(o.right[2].x + o.right[2].w, o.x1, .01)); CHECK(approx(o.tray.x, o.icons[0].x - kPad, .01)); CHECK(approx(o.tray.x + o.tray.w, o.icons[9].x + 46 + kPad, .01)); CHECK(apart(o.left, kBarGap)); CHECK(apart(o.right, kBarGap)); CHECK(approx(o.tray.x, o.left[2].x + o.left[2].w + kBarGap, .01)); }
TEST(bar_zoom_grows_under_mouse) {
  auto i = in(); auto a = layout_bar(i); i.mouse = a.icons[4].x + 23; i.zoom = 1; auto b = layout_bar(i); CHECK(approx(b.icons[4].w, 46 * 1.42, .1)); CHECK(b.icons[3].w > b.icons[2].w && b.icons[2].w > 46); CHECK(b.icons[0].w == 46 && b.icons[9].w == 46); CHECK(approx(b.icons[4].y + b.icons[4].h, a.icons[4].y + 46, .01)); CHECK(apart(b.icons, kIconGap)); CHECK(i.mouse >= b.icons[4].x && i.mouse <= b.icons[4].x + b.icons[4].w); CHECK(b.x0 <= a.x0 && b.x1 >= a.x1);
  i.zoom = 0; auto c = layout_bar(i); CHECK(c.icons[4] == a.icons[4]);
}
TEST(bar_mouse_always_over_the_right_icon) { auto i = in(); auto a = layout_bar(i); i.zoom = 1; for (int k = 0; k < 10; ++k) { i.mouse = a.icons[k].x + 23; auto b = layout_bar(i); CHECK(icon_at(b, i.mouse) == k); } }
TEST(bar_many_apps_shrink_but_glucose_stays) { for (int n : {14, 20, 30, 45, 70}) { auto i = in(n); auto o = layout_bar(i); CHECK(width(o) <= 1536 - 24 + .6f); CHECK(o.left[0].w == 152); CHECK(o.icons.size() == size_t(n)); CHECK(apart(o.icons, 2)); CHECK(o.icon <= 46); } CHECK(layout_bar(in(14)).left[2].w > 0); }
TEST(bar_least_important_goes_first) { auto i = in(18); auto o = layout_bar(i); if (o.right[1].w > 0) CHECK(o.right[0].w > 0); int kept = (o.right[1].w > 0) + (o.right[0].w > 0) + (o.right[2].w > 0); CHECK(kept <= 3); i.screen = 900; o = layout_bar(i); CHECK(o.right[1].w == 0); CHECK(o.left[0].w == 152); CHECK(width(o) <= 900 - 24 + .6f); }
TEST(bar_works_without_apps_or_sides) { BarIn i; i.apps = 3; auto o = layout_bar(i); CHECK(approx(o.tray.x + o.tray.w / 2, 768, .6)); i.apps = 0; i.left = {152}; i.left_rank = {0}; o = layout_bar(i); CHECK(o.tray.w == 0); CHECK(approx(o.left[0].x + 76, 768, .6)); }
TEST(bar_separator_leaves_room) { auto i = in(6); auto a = layout_bar(i); i.gap_after = 2; auto b = layout_bar(i); CHECK(approx((b.icons[3].x - b.icons[2].x) - (a.icons[3].x - a.icons[2].x), 9, .01)); CHECK(approx(b.icons[2].x - b.icons[1].x, 54, .01)); }
TEST(bar_icon_hit) { auto o = layout_bar(in()); CHECK(icon_at(o, o.icons[0].x + 1) == 0); CHECK(icon_at(o, o.icons[9].x + 45) == 9); CHECK(icon_at(o, o.tray.x - 5) == -1); CHECK(icon_at(o, o.icons[2].x + 49) == 2); }
TEST(bar_figures_stay_longer_than_the_clock) {  // cu peste douăzeci de iconițe, cifrele de diabet nu pleacă pentru ele
  for (int n : {10, 16, 20, 25}) { BarIn i; i.left = {152, 104, 104, 116, 92}; i.left_rank = {0, 3, 2, 5, 4}; i.right = {146, 126, 84, 100}; i.right_rank = {12, 9, 8, 7}; i.apps = n; auto o = layout_bar(i); for (int k : {0, 1, 2, 4}) CHECK(o.left[size_t(k)].w > 0); CHECK(o.icon >= 26); CHECK(width(o) <= 1536 - 24 + .6f); CHECK(o.left[3].w > 0); } }
