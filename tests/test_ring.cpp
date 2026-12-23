// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/backdrop.h"
#include "app/glass.h"
#include "app/ring_view.h"
#include "core/demo.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include "core/trend.h"
static constexpr int64_t N = 1'798'000'000'000; static const RectI kDesk{0, 0, 1536, 960};
static Snapshot demo() { auto r = demo_fetch("steady", N, N - 86'400'000, N); Snapshot n; n.last24h = r.readings; n.extras = r.extras; n.source = r.status; n.delta = delta5(n.last24h); n.predict = 130; return n; }
static Settings ringed() { Settings s; s.theme = "jucatori"; s.widgets = ring_layout(Therapy::Pens, kDesk); s.layout = "jucatori"; return s; }
static bool apart(RectI a, RectI b) { return a.x >= b.x + b.w || b.x >= a.x + a.w || a.y >= b.y + b.h || b.y >= a.y + a.h; }
TEST(ring_layout_fits_every_screen) { for (auto a : {kDesk, RectI{0, 0, 1536, 912}, RectI{0, 0, 1920, 1080}, RectI{0, 0, 1280, 720}, RectI{0, 0, 1366, 768}}) for (auto t : {Therapy::Pens, Therapy::Pump, Therapy::None}) { auto v = ring_layout(t, a); CHECK(v.size() == 5); for (size_t i = 0; i < v.size(); ++i) { auto& r = v[i].rc; CHECK(r.x >= 0 && r.y >= 0 && r.x + r.w <= a.w && r.y + r.h <= a.h - 60); for (size_t k = 0; k < i; ++k) CHECK(apart(r, v[k].rc)); for (auto& p : v[i].pieces) CHECK(p.rc.x + p.rc.w <= 1.001f && p.rc.y + p.rc.h <= 1.001f); } } }
TEST(ring_keeps_the_mans_layout) {  // aranjarea lui nu se pierde niciodată
  Day d{2027, 3, 1}; Settings s; s.widgets = default_layout(Therapy::Pens); s.widgets[0].rc.x = 777; auto mine = s.widgets; CHECK(!fit_layout(s, d, kDesk)); pick_theme(s, "spatial", d); CHECK(fit_layout(s, d, kDesk)); CHECK(s.layout == "spatial" && s.kept[""] == mine && s.widgets[0].id == "spatial-glicemie"); CHECK(!fit_layout(s, d, kDesk)); s.widgets[1].rc.x = 5; auto his = s.widgets;
  TmpDir q; CHECK(save_settings(q.p, s)); s = load_settings(q.p); CHECK(s.kept[""] == mine && s.widgets == his && s.layout == "spatial"); pick_theme(s, "sticla", d); CHECK(fit_layout(s, d, kDesk)); CHECK(s.widgets == mine); CHECK(s.kept["spatial"] == his); pick_theme(s, "spatial", d); fit_layout(s, d, kDesk); CHECK(s.widgets == his);
  s.fx.holidays = true; Day x{2026, 12, 24}; CHECK(fit_layout(s, x, kDesk)); CHECK(s.widgets == mine); CHECK(fit_layout(s, {2026, 12, 27}, kDesk)); CHECK(s.widgets == his); }
TEST(ring_ring_scale) { CHECK(ring_part(40, 70, 180) == 0); CHECK(approx(ring_part(70, 70, 180), .16, .001)); CHECK(approx(ring_part(180, 70, 180), .66, .001)); CHECK(ring_part(900, 70, 180) == 1); CHECK(ring_part(10, 70, 180) == 0); float last = -1; for (int v = 40; v <= 400; v += 5) { float p = ring_part(v, 70, 180); CHECK(p >= last); last = p; } }
TEST(ring_ring_shows_warnings) {  // ce e în neregulă se vede și aici, la fel ca în celelalte teme
  auto s = demo(); auto set = ringed(); auto t = find_theme("jucatori"); auto pix = [&](const Snapshot& n, Look l, int64_t now) { Canvas c(300, 300, 1, t.font); draw_ring(c, {0, 0, 300, 300}, n, set, t, l, now); return c.pixels(); }; auto ok = pix(s, {}, N); CHECK(pix(s, {true, false}, N) != ok); CHECK(pix(s, {false, true}, N) != ok); CHECK(pix(s, {}, N + at(20)) != pix(s, {}, N + at(5))); CHECK(!pix({}, {}, N).empty()); CHECK(!banner_text(set.widgets[0], s, set, {false, true}).empty()); CHECK(banner_text(set.widgets[1], s, set, {false, true}).empty()); }
TEST(ring_corners_are_cut) { std::vector<uint32_t> v(100 * 60, 0xFFFFFFFFu); cut_corners(v, 100, {10, 5, 80, 50}, 12); CHECK(v[5 * 100 + 10] == 0); CHECK(v[54 * 100 + 89] == 0); CHECK(v[5 * 100 + 89] == 0xFFFFFFFFu); CHECK(v[30 * 100 + 50] == 0xFFFFFFFFu); CHECK(v[4 * 100 + 10] == 0xFFFFFFFFu); cut_corners(v, 100, {-5, -5, 300, 300}, 40); CHECK(true); }
