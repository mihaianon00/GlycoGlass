// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/backdrop.h"
#include "app/desk_layer.h"
#include "app/desk_shell.h"
#include "app/christmas.h"
#include "app/glass.h"
#include "app/ring_view.h"
#include "app/hud_view.h"
#include "app/icon_styles.h"
#include "app/pill.h"
#include "app/play_pieces.h"
#include "app/theme_view.h"
#include "app/top_bar.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include "ui/palette.h"
#include <algorithm>
#include <format>
#include <map>
static bool shot(const char* n, Canvas& c) { wchar_t d[300]; auto p = c.pixels(); return !GetEnvironmentVariableW(L"DL_SHOTS", d, 300) || save_png(std::filesystem::path(d) / n, p, c.pw(), c.ph()); }
TEST(themeview_gallery_picks) {
  std::string got, paint; int win = 0, set = 0; Gallery g; for (auto id : {"sticla", "flori", "copii", "jucatori"}) { auto t = find_theme(id); Canvas c(int(kGalleryW * 2), int(kGalleryH * 2), 2, t.font); c.fill({0, 0, kGalleryW, kGalleryH}, 0, t.bright ? 0xF3E4ECFF : 0x0F1D2EFF); Ui u(c, t); build_gallery(u, id, g, {[&](const std::string& s) { got = s; }, [&] { ++win; }, [&] { ++set; }, id == std::string("spatial") ? "alese-120" : "reci", [&](const std::string& c, bool) { paint = c; }}); for (int i = 0; i < kThemes; ++i) { CHECK(u.press(theme_card(i).name)); CHECK(got == theme_card(i).id); } const char* ids[] = {"", "calde", "reci", "moderne", "blande"}; for (int i = 0; i < 5; ++i) { paint = "?"; CHECK(u.press(ro::kColors[i])); CHECK(paint == ids[i]); } CHECK(u.press(ro::kColors[5]) && paint.starts_with("alese-")); CHECK(u.press(ro::kWindowsCard)); CHECK(u.press(ro::kThemeMore)); for (auto& h : u.hots) CHECK(h.r.x >= 0 && h.r.x + h.r.w <= kGalleryW && h.r.y + h.r.h <= kGalleryH); CHECK(shot((std::string("galerie-") + id + ".png").c_str(), c)); } CHECK(win == 4 && set == 4); g.forget(); CHECK(g.pic[0].empty());
}
TEST(themeview_names) { for (int i = 0; i < kThemes; ++i) CHECK(find_theme(theme_card(i).id).id == theme_card(i).id); CHECK(std::wstring(theme_name("spatial")) == ro::kSpatialTheme); CHECK(std::wstring(theme_name("??")) == ro::kGlassTheme); CHECK(theme_card(-4).id == std::string("sticla") && theme_card(99).id == std::string("sticla")); }
TEST(themeview_switching_keeps_layout) { Settings s; RectI a{0, 28, 1536, 850}; s.widgets = hud_layout(Therapy::Pens, a); s.hud_ready = true; s.widgets[1].rc.x += 37; auto mine = s.widgets; Day d{2026, 5, 5}; for (int i : {1, 3, 1, 4, 0}) { pick_theme(s, theme_card(i).id, d); fit_layout(s, d, a); CHECK(active_theme(s, d) == theme_card(i).id); } CHECK(s.widgets == mine); }
TEST(themeview_topbar_menu) { Snapshot n; Live l; l.snap = &n; Settings s; bool any = false; for (auto& i : top_items(l, s, find_theme(""), L"Program", 1536, 330)) any |= i.kind == TopItem::Themes; CHECK(any); }
TEST(themeview_name_lines) { Canvas c(8, 8, 1, find_theme("").font); TextStyle t{12.4f, 0, 620}; auto ok = [&](const wchar_t* s) { auto v = name_lines(c, s, 95, t); CHECK(!v.empty() && v.size() <= 2); for (auto& x : v) CHECK(c.measure(x, t) <= 96); return v; }; CHECK(ok(L"Coș").size() == 1); CHECK(ok(L"Listă de cumpărături.txt").size() == 2); CHECK(ok(L"UnNumeFoarteLungFărăNiciunSpațiuCareNuÎncapeNicăieri.docx").back().ends_with(L"…")); CHECK(ok(L"Un nume lung cu foarte multe cuvinte care continuă și tot continuă").size() == 2); ok(L""); }
TEST(themeview_pill) { Snapshot n; n.last24h = {{utc_now_ms() - 60'000, 142, Trend::Flat}}; for (auto id : {"sticla", "flori", "spatial", "copii", "jucatori"}) { auto t = find_theme(id); Canvas c(int(kPillW * 2), int(kPillH * 4), 2, t.font); Settings s; draw_pill(c, glance(n, s, t, false, false, utc_now_ms()), t, false); c.push({0, kPillH}); draw_pill(c, glance(n, s, t, false, false, utc_now_ms()), t, true); c.pop(); CHECK(shot((std::string("pastila-") + id + ".png").c_str(), c)); } }
TEST(themeview_read_format) { DeskRead r{{{L"Coș", kBinItem, DeskGroup::System, 4, 5}}, true}; auto b = unpack_read(pack_read(r)); CHECK(b && b->placed && b->items == r.items); CHECK(!unpack_read("")); CHECK(!unpack_read("altceva")); auto e = unpack_read(pack_read({})); CHECK(e && e->items.empty() && !e->placed); }
TEST(themeview_put_back_needs_a_file) { TmpDir d; CHECK(put_back_desk(d.p / "lipseste.txt") == 0); }
TEST(themeview_desk_picture) {  // biroul în fiecare temă, cu iconițe inventate
  Settings s; s.widgets = hud_layout(Therapy::Pens, {0, 28, 1536, 850}); s.bar.pins = {{L"Program unu", L"C:\\u.lnk"}, {L"Al doilea program", L"C:\\d.lnk"}, {L"Joc", L"C:\\j.lnk"}}; auto v = demo_desk(s); order_desk(v, DeskOrder::Groups); CHECK(v[0].target == kPcItem && v[1].target == kBinItem); CHECK(v.size() >= 12);
  for (auto id : {"sticla", "flori", "copii", "jucatori"}) { auto t = find_theme(id); auto z = desk_cell(s.desk); std::vector<RectF> busy; for (auto& w : s.widgets) busy.push_back({float(w.rc.x), float(w.rc.y), float(w.rc.w), float(w.rc.h)}); auto cells = desk_cells({6, 34, 1524, 840}, busy, float(z.cx), float(z.cy), desk_place(s.desk, t)); CHECK(cells.size() >= v.size()); if (desk_place(s.desk, t) == DeskPlace::Sides) { split_sides(cells, int(v.size())); int left = 0; for (size_t i = 0; i < v.size(); ++i) left += cells[i].block == 1; CHECK(std::abs(left * 2 - int(v.size())) <= 1); } s.theme = id; auto bg = draw_wall(wall_key(s, id), 1536, 960); Canvas c(1536, 960, 1, t.font, bg.data()); for (size_t i = 0; i < v.size() && i < cells.size(); ++i) draw_desk_cell(c, cells[i].r, v[i].name, own_icon_as(i == 0 ? "laptop" : i == 1 ? "cos" : v[i].group == DeskGroup::Folder ? "fisiere" : v[i].group == DeskGroup::App ? "lansator" : "hartie", IconStyle::Hud, t), t, float(s.desk.icon), true, i == 3, false); CHECK(shot((std::string("birou-") + id + ".png").c_str(), c)); } }
