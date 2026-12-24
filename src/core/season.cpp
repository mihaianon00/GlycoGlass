// SPDX-License-Identifier: GPL-3.0-only
#include "core/season.h"
#include "ui/palette.h"
#include "core/strings_ro.h"
#include <windows.h>
#include <algorithm>
#include <chrono>
#include <utility>
Day today() { SYSTEMTIME t; GetLocalTime(&t); return {t.wYear, t.wMonth, t.wDay}; }
std::string active_theme(const Settings& s, Day d) { return s.fx.holidays && d.m == 12 && d.d <= 26 ? "craciun" : s.theme; }
const std::string& colors_of(const Settings& s, const std::string& id) { static const std::string own; auto i = s.look.tints.find(id); return i == s.look.tints.end() ? own : i->second; } const std::string& colors_of(const Settings& s) { return colors_of(s, active_theme(s, today())); }
void set_colors(Settings& s, const std::string& c) { auto id = active_theme(s, today()); if (auto p = palette_id(palette_from(c)); p.empty()) s.look.tints.erase(id); else s.look.tints[id] = p; }  // numai tema de acum: celelalte rămân cum sunt
const std::string& picture_of(const Settings& s, const std::string& id) { static const std::string own; auto i = s.look.pictures.find(id); return i == s.look.pictures.end() ? own : i->second; }
void set_picture(Settings& s, const std::string& p) { auto id = active_theme(s, today()); if (p.empty()) s.look.pictures.erase(id); else s.look.pictures[id] = p; }  // la fel: fundalul ales e numai al temei de acum
Palette palette_of(const Settings& s) { return palette_from(colors_of(s)); }
void wear_colors(const Settings& s) {
  static const bool kept = [] { std::vector<uint32_t> v{0xEF5148, 0xDB3A33, 0x9E2620, 0xD93A33, 0xC62F2A, 0xB45309, 0x12805A, 0xE5484D, 0xF23B4E, 0xFEBC2E, 0x28C840, 0xFF5F57, 0xD99A12, 0x1C9E31, 0xD93A33, 0xFFD36A}; for (auto id : {"sticla", "spatial", "craciun", "flori", "jungla", "copii", "jucatori"}) for (auto t : {find_theme(id), night(find_theme(id))}) for (auto c : {t.ok, t.high, t.low}) v.push_back(c >> 8); keep_colors(std::move(v)); return true; }(); (void)kept; use_palette(palette_of(s)); }
Theme theme_of(const Settings& s) { auto t = find_theme(active_theme(s, today())); if (palette_of(s).tone == Shade::Modern && !t.falls && !t.winter) t.falls = 5; return t; }  // la culorile moderne vin și scânteile
int days_to_christmas(Day d) {
  if (d.m == 12 && (d.d == 25 || d.d == 26)) return 0; using namespace std::chrono; auto at = [](int y, int m, int q) { return sys_days(year(y) / month(unsigned(m)) / day(unsigned(q))); }; auto t = at(d.y, d.m, d.d), c = at(d.y, 12, 25); if (c < t) c = at(d.y + 1, 12, 25); return int((c - t).count());
}
std::wstring days_word(int n) { if (n == 1) return L"zi"; int r = n % 100; return n && (r == 0 || r >= 20) ? L"de zile" : L"zile"; }
std::wstring christmas_line(Day d) { int n = days_to_christmas(d); return n == 0 ? ro::kXmasHappy : n == 1 ? ro::kXmasEve : n == 2 ? ro::kXmasTree : n <= 24 ? ro::kXmasSoon : ro::kXmasFar; }
FxShow fx_show(const Settings& s, const Theme& t, const FxState& w) {
  if (!t.falls || !s.fx.on || w.alarm || w.full_screen || w.still || (w.battery && !s.fx.battery)) return {}; if (!t.winter) return {s.fx.snow, false, false}; return {s.fx.snow, s.fx.lights, s.fx.santa};
}
void pick_theme(Settings& s, const std::string& id, Day d) { if (id == active_theme(s, d)) return; s.theme = id; if (id != "craciun") s.fx.holidays = false; }
void set_holidays(Settings& s, bool on, Day d) { auto now = active_theme(s, d); s.fx.holidays = on; if (on && s.theme == "craciun") s.theme = "sticla"; if (!on) s.theme = now; }  // pornită: după 26 decembrie revine tema obișnuită; oprită: rămâne ce se vede acum
bool fit_layout(Settings& s, Day d, RectI a) { auto want = layout_key(find_theme(active_theme(s, d))); if (want == s.layout) return false; if (want == "spatial" && s.bar.side == BarSide::Bottom) { s.side_was = int(s.bar.side); s.bar.side = BarSide::Left; } else if (s.layout == "spatial" && s.side_was >= 0) { if (s.bar.side == BarSide::Left) s.bar.side = BarSide(s.side_was); s.side_was = -1; }  /* la Spațial docul stă în stânga; la plecare revine unde era */ s.kept[s.layout] = std::move(s.widgets); s.widgets.clear(); if (auto i = s.kept.find(want); i != s.kept.end()) { s.widgets = std::move(i->second); s.kept.erase(i); } if (s.widgets.empty()) s.widgets = make_layout(want, s.therapy, a); s.layout = want; return true; }
static constexpr const char* kXmasIds[] = {"craciun-zile", "craciun-muzica"};
bool has_christmas(const Settings& s) { return std::any_of(s.widgets.begin(), s.widgets.end(), [](auto& w) { return w.id == kXmasIds[0] || w.id == kXmasIds[1]; }); }
void remove_christmas(Settings& s) { auto v = s.widgets; std::erase_if(v, [](auto& w) { return w.id == kXmasIds[0] || w.id == kXmasIds[1]; }); if (!v.empty()) s.widgets = std::move(v); }
static RectI free_place(const Settings& s, RectI a, int w, int h) {  // de la dreapta la stânga, de sus în jos, sub luminițe și deasupra barei
  int e = w < 240 ? 22 : 40, gap = w < 240 ? 6 : 16; for (int x = a.x + a.w - w - e; x >= a.x + e; x -= 20) for (int y = a.y + 88; y + h <= a.y + a.h - 130; y += 10) { bool ok = true; for (auto& o : s.widgets) ok &= x >= o.rc.x + o.rc.w + gap || o.rc.x >= x + w + gap || y >= o.rc.y + o.rc.h + gap || o.rc.y >= y + h + gap; if (ok) return {x, y, w, h}; }
  return {a.x + a.w - w - e, a.y + 88, w, h};
}
void adopt_hud(Settings& s, RectI a) {
  if (std::exchange(s.hud_ready, true)) return; auto swap_in = [&](std::vector<Widget>& v) {
    if (v.empty()) return; for (auto& w : v) for (auto& p : w.pieces) if (p.kind == PieceKind::Hud) return; auto n = hud_layout(s.therapy, a); std::erase_if(v, [&](auto& w) { bool big = w.id == "glicemie"; for (auto& p : w.pieces) big |= p.kind == PieceKind::Value; return big; }); for (auto& w : v) for (auto& q : n) if (w.id == q.id) { w.rc = q.rc; if (w.id == "detalii") w.pieces = q.pieces; } v.insert(v.begin(), n[0]); };
  if (s.layout.empty()) swap_in(s.widgets); if (auto i = s.kept.find(""); i != s.kept.end()) swap_in(i->second); if (has_christmas(s)) { remove_christmas(s); add_christmas(s, a); }
}
void adopt_panels(Settings& s, RectI a) {  // panoul mic „detalii” și HUD-ul lat lasă loc panourilor de diabet; un widget făcut de om nu se mută și nu se acoperă
  if (std::exchange(s.panels_ready, true)) return; auto upgrade = [&](std::vector<Widget>& v) {
    bool hud = false; for (auto& w : v) { hud |= w.id == "hud"; if (w.id.starts_with("diabet-")) return; } if (!hud) return; bool xmas = std::any_of(v.begin(), v.end(), [](auto& w) { return w.id == kXmasIds[0] || w.id == kXmasIds[1]; }); auto n = hud_layout(s.therapy, a); std::erase_if(v, [](auto& w) { return w.id == "hud" || w.id == "detalii" || w.id == kXmasIds[0] || w.id == kXmasIds[1]; }); auto own = v; v = {n[0]};
    for (size_t i = 1; i < n.size(); ++i) { auto& r = n[i].rc; if (std::none_of(own.begin(), own.end(), [&](auto& o) { return r.x < o.rc.x + o.rc.w && o.rc.x < r.x + r.w && r.y < o.rc.y + o.rc.h && o.rc.y < r.y + r.h; })) v.push_back(n[i]); } v.insert(v.end(), own.begin(), own.end()); if (xmas) { std::swap(v, s.widgets); add_christmas(s, a); std::swap(v, s.widgets); } };
  if (s.layout.empty()) upgrade(s.widgets); if (auto i = s.kept.find(""); i != s.kept.end()) { auto v = std::move(i->second); upgrade(v); s.kept[""] = std::move(v); }
}
void add_christmas(Settings& s, RectI a) {
  if (has_christmas(s)) return; Widget z; z.id = kXmasIds[0]; bool slim = has_hud(s); z.rc = slim ? free_place(s, a, 206, 150) : free_place(s, a, 360, 176); z.pieces = {{PieceKind::Christmas, {.07f, .13f, .86f, .76f}, {}}}; s.widgets.push_back(z); Widget m; m.id = kXmasIds[1]; m.rc = slim ? free_place(s, a, 206, 124) : free_place(s, a, 360, 152); m.pieces = {{PieceKind::MusicBox, {.07f, .16f, .86f, .72f}, {}}}; s.widgets.push_back(m);
}
