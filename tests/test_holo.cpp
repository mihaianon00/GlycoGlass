// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/backdrop.h"
#include "app/glass.h"
#include "app/holo.h"
#include "core/demo.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include "core/trend.h"
static constexpr int64_t N = 1'798'000'000'000; static const RectI kDesk{0, 0, 1536, 960};
static Snapshot demo() { auto r = demo_fetch("steady", N, N - 86'400'000, N); Snapshot n; n.last24h = r.readings; n.extras = r.extras; n.source = r.status; n.delta = delta5(n.last24h); n.predict = 130; return n; }
static Settings holo() { Settings s; s.theme = "holo"; s.widgets = holo_layout(Therapy::Pens, kDesk); s.layout = "holo"; return s; }
static bool apart(RectI a, RectI b) { return a.x >= b.x + b.w || b.x >= a.x + a.w || a.y >= b.y + b.h || b.y >= a.y + a.h; }
TEST(holo_theme) { auto t = find_theme("holo"); CHECK(t.id == "holo" && t.neon && !t.winter); CHECK(!find_theme("sticla").neon); }
TEST(holo_layout_fits_every_screen) { for (auto a : {kDesk, RectI{0, 0, 1536, 912}, RectI{0, 0, 1920, 1080}, RectI{0, 0, 1280, 720}, RectI{0, 0, 1366, 768}}) for (auto t : {Therapy::Pens, Therapy::Pump, Therapy::None}) { auto v = holo_layout(t, a); CHECK(v.size() == 5); for (size_t i = 0; i < v.size(); ++i) { auto& r = v[i].rc; CHECK(r.x >= 0 && r.y >= 0 && r.x + r.w <= a.w && r.y + r.h <= a.h - 60); for (size_t k = 0; k < i; ++k) CHECK(apart(r, v[k].rc)); for (auto& p : v[i].pieces) CHECK(p.rc.x + p.rc.w <= 1.001f && p.rc.y + p.rc.h <= 1.001f); } } }
TEST(holo_keeps_the_mans_layout) {  // aranjarea lui nu se pierde niciodată
  Day d{2027, 3, 1}; Settings s; s.widgets = default_layout(Therapy::Pens); s.widgets[0].rc.x = 777; auto mine = s.widgets; CHECK(!fit_layout(s, d, kDesk)); pick_theme(s, "holo", d); CHECK(fit_layout(s, d, kDesk)); CHECK(s.layout == "holo" && s.kept[""] == mine && s.widgets[0].id == "hud"); CHECK(!fit_layout(s, d, kDesk)); s.widgets[1].rc.x = 5; auto his = s.widgets;
  TmpDir q; CHECK(save_settings(q.p, s)); s = load_settings(q.p); CHECK(s.kept[""] == mine && s.widgets == his && s.layout == "holo"); pick_theme(s, "sticla", d); CHECK(fit_layout(s, d, kDesk)); CHECK(s.widgets == mine); CHECK(s.kept["holo"] == his); pick_theme(s, "holo", d); fit_layout(s, d, kDesk); CHECK(s.widgets == his);
  s.fx.holidays = true; Day x{2026, 12, 24}; CHECK(fit_layout(s, x, kDesk)); CHECK(s.widgets == mine); CHECK(fit_layout(s, {2026, 12, 27}, kDesk)); CHECK(s.widgets == his); }
TEST(holo_ring_scale) { CHECK(ring_part(40, 70, 180) == 0); CHECK(approx(ring_part(70, 70, 180), .16, .001)); CHECK(approx(ring_part(180, 70, 180), .66, .001)); CHECK(ring_part(900, 70, 180) == 1); CHECK(ring_part(10, 70, 180) == 0); float last = -1; for (int v = 40; v <= 400; v += 5) { float p = ring_part(v, 70, 180); CHECK(p >= last); last = p; } }
TEST(holo_ring_shows_warnings) {  // ce e în neregulă se vede și aici, la fel ca în celelalte teme
  auto s = demo(); auto set = holo(); auto t = find_theme("holo"); auto pix = [&](const Snapshot& n, Look l, int64_t now) { Canvas c(300, 300, 1, t.font); draw_ring(c, {0, 0, 300, 300}, n, set, t, l, now); return c.pixels(); }; auto ok = pix(s, {}, N); CHECK(pix(s, {true, false}, N) != ok); CHECK(pix(s, {false, true}, N) != ok); CHECK(pix(s, {}, N + at(20)) != pix(s, {}, N + at(5))); CHECK(!pix({}, {}, N).empty()); CHECK(!banner_text(set.widgets[0], s, set, {false, true}).empty()); CHECK(banner_text(set.widgets[1], s, set, {false, true}).empty()); }
TEST(holo_corners_are_cut) { std::vector<uint32_t> v(100 * 60, 0xFFFFFFFFu); cut_corners(v, 100, {10, 5, 80, 50}, 12); CHECK(v[5 * 100 + 10] == 0); CHECK(v[54 * 100 + 89] == 0); CHECK(v[5 * 100 + 89] == 0xFFFFFFFFu); CHECK(v[30 * 100 + 50] == 0xFFFFFFFFu); CHECK(v[4 * 100 + 10] == 0xFFFFFFFFu); cut_corners(v, 100, {-5, -5, 300, 300}, 40); CHECK(true); }
TEST(holo_picture) {  // tot ecranul, așa cum îl așază tema
  wchar_t d[300]; auto s = demo(); auto t = find_theme("holo"); SysInfo y{82, 18, 46, 42, false, false, true, true, 181, 512, L"Acasă"}; Notices n{{1, L"WhatsApp", L"", L"Ana", L"Ajung la șapte", N - at(12)}, {2, L"", L"", L"Calendar", L"Întâlnire joi, ora 10", N - at(90)}, {3, L"", L"", L"Copie de siguranță", L"Gata", N - at(200)}}; Look l; l.sys = &y; l.notes = &n; constexpr int W = 1920, H = 1200; float k = 1.25f;
  auto bg = draw_space(W, H); Canvas c(W, H, k, t.font, bg.data()); for (auto& w : holo().widgets) { int gw = int(w.rc.w * k), gh = int(w.rc.h * k), gx = int(w.rc.x * k), gy = int(w.rc.y * k); std::vector<uint32_t> g(size_t(gw) * gh, 0); if (w.glass != "fara") { std::vector<uint32_t> part(size_t(gw) * gh); for (int j = 0; j < gh; ++j) std::copy_n(bg.begin() + ptrdiff_t(gy + j) * W + gx, gw, part.begin() + ptrdiff_t(j) * gw); g = make_glass(part, gw, gh, readable(themed(glass_style(w.glass, t.radius, k), t), part, t.light)); cut_corners(g, gw, {0, 0, gw, gh}, int(kCut * k)); } Canvas in(gw, gh, k, t.font, g.data()); if (w.glass != "fara") draw_frame(in, {0, 0, in.w(), in.h()}, t); draw_widget(in, w, s, holo(), t, l, N); c.image(in, {gx / k, gy / k}); }
  auto v = c.pixels(); CHECK(v != bg); if (GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) { save_png(std::filesystem::path(d) / "holo.png", v, W, H); save_jpg(std::filesystem::path(d) / "mare-holo.jpg", draw_space(3072, 1920), 3072, 1920); for (auto id : {"flori", "jungla", "copii", "jucatori"}) save_jpg(std::filesystem::path(d) / (std::string("mare-") + id + ".jpg"), draw_backdrop(id, 3072, 1920), 3072, 1920); } }
