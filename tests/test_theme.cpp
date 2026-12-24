// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/glass.h"
#include "core/season.h"
#include <windows.h>
#include <cmath>
#include <filesystem>
#include <fstream>
namespace { struct TmpT { std::filesystem::path p; explicit TmpT(const char* json = nullptr) { static int n = 0; p = std::filesystem::temp_directory_path() / ("dl_tema_" + std::to_string(GetCurrentProcessId()) + "_" + std::to_string(n++)); std::filesystem::create_directories(p); if (json) std::ofstream(p / "settings.json", std::ios::binary) << json; } ~TmpT() { std::error_code e; std::filesystem::remove_all(p, e); } }; }
static double lin(double v) { v /= 255; return v <= .04045 ? v / 12.92 : std::pow((v + .055) / 1.055, 2.4); }
static double lum(uint32_t rgb) { return .2126 * lin(rgb >> 16 & 255) + .7152 * lin(rgb >> 8 & 255) + .0722 * lin(rgb & 255); }
static double contrast(uint32_t a, uint32_t b) { double x = lum(a), y = lum(b); if (x < y) std::swap(x, y); return (x + .05) / (y + .05); }
TEST(theme_unknown_is_main) { CHECK(find_theme("ceva").id == "sticla"); CHECK(find_theme("").id == "sticla"); CHECK(find_theme("craciun").id == "craciun"); CHECK(!find_theme("sticla").winter); CHECK(find_theme("craciun").winter); }
TEST(theme_main_look_unchanged) { auto t = find_theme("sticla"); CHECK(t.ok == 0x5CF0D8FF && t.high == 0xFFC65AFF && t.low == 0xFF6B78FF && t.radius == 30 && t.tint == 0 && t.light == 110); }
TEST(theme_holidays_only_when_accepted) {
  Settings s; CHECK(active_theme(s, {2026, 12, 23}) == "sticla"); s.fx.holidays = true; CHECK(active_theme(s, {2026, 12, 1}) == "craciun"); CHECK(active_theme(s, {2026, 12, 26}) == "craciun");
  CHECK(active_theme(s, {2026, 11, 30}) == "sticla"); CHECK(active_theme(s, {2026, 12, 27}) == "sticla"); s.theme = "craciun"; CHECK(active_theme(s, {2026, 7, 1}) == "craciun"); }
TEST(theme_days_to_christmas) {
  CHECK(days_to_christmas({2026, 12, 23}) == 2); CHECK(days_to_christmas({2026, 12, 24}) == 1); CHECK(days_to_christmas({2026, 12, 25}) == 0); CHECK(days_to_christmas({2026, 12, 26}) == 0); CHECK(days_to_christmas({2026, 12, 27}) == 363);
  CHECK(days_to_christmas({2027, 12, 27}) == 364); CHECK(days_to_christmas({2026, 12, 1}) == 24);
  CHECK(days_word(1) == L"zi"); CHECK(days_word(2) == L"zile"); CHECK(days_word(19) == L"zile"); CHECK(days_word(20) == L"de zile"); CHECK(days_word(24) == L"de zile"); CHECK(days_word(101) == L"zile"); CHECK(days_word(119) == L"zile"); CHECK(days_word(363) == L"de zile"); }
TEST(theme_effects_stop_rules) {
  Settings s; s.theme = "craciun"; s.fx.battery = false; auto t = find_theme("craciun"); FxState ok; auto f = fx_show(s, t, ok); CHECK(f.snow && f.lights && f.santa);
  for (bool FxState::* why : {&FxState::alarm, &FxState::full_screen, &FxState::battery, &FxState::still}) { FxState x; x.*why = true; CHECK(!fx_show(s, t, x).any()); }
  FxState b; b.battery = true; s.fx.battery = true; CHECK(fx_show(s, t, b).any()); b.alarm = true; CHECK(!fx_show(s, t, b).any());
  s.fx.on = false; CHECK(!fx_show(s, t, ok).any()); s.fx.on = true; s.fx.snow = false; f = fx_show(s, t, ok); CHECK(!f.snow && f.lights && f.santa); CHECK(!fx_show(s, find_theme("sticla"), ok).any()); }
TEST(theme_text_is_readable_on_any_background) {  // cel mai greu caz: fundal alb, negru sau zăpadă
  auto t = find_theme("craciun"); for (auto id : {"spatial", "flori", "jungla", "copii", "jucatori"}) for (auto kind : {"clar", "mat"}) for (uint32_t bg : {0xFFFFFFFFu, 0xFF000000u, 0xFFF4C6DAu, 0xFF2E8A4Au, 0xFF808080u}) { auto q = find_theme(id); std::vector<uint32_t> v(120 * 80, bg); auto mid = make_glass(v, 120, 80, readable(themed(glass_style(kind, 20, 1), q), v, q.light))[40 * 120 + 60] & 0xFFFFFF; for (auto c : {q.ink, q.ok, q.high, q.low}) { double k = contrast(c >> 8, mid); if (k < 4.5) printf("  %s %s fundal %06x culoare %06x contrast %.2f\n", id, kind, bg & 0xFFFFFF, c >> 8, k); CHECK(k >= 4.5); } }
  for (auto kind : {"clar", "mat", "contrast"}) for (uint32_t bg : {0xFFFFFFFFu, 0xFF000000u, 0xFFFAFDFFu, 0xFF27468Au}) {
    std::vector<uint32_t> v(120 * 80, bg); auto g = make_glass(v, 120, 80, readable(themed(glass_style(kind, 20, 1), t), v, t.light)); auto mid = g[40 * 120 + 60] & 0xFFFFFF;
    for (auto c : {t.ink, t.ok, t.high, t.low, t.accent}) { double k = contrast(c >> 8, mid); if (k < 4.5) printf("  %s fundal %06x culoare %06x contrast %.2f\n", kind, bg & 0xFFFFFF, c >> 8, k); CHECK(k >= 4.5); } }
  std::vector<uint32_t> w(120 * 80, 0xFFFFFFFFu); auto old = make_glass(w, 120, 80, readable(themed(glass_style("clar", 20, 1), t), w, 110))[40 * 120 + 60] & 0xFFFFFF; CHECK(contrast(t.low >> 8, old) < 4.5); }  // proba chiar prinde o sticlă prea deschisă
TEST(theme_settings_roundtrip) {
  TmpT t; auto& d = t.p; Settings s; s.widgets = default_layout(Therapy::Pens); s.theme = "craciun"; s.fx = {false, false, false, false, false, false, true, true, true, 2, .6f}; s.look.tiles = s.look.joined = s.look.space = false; s.look.pictures = {{"craciun", "amurg"}, {"flori", "windows"}}; CHECK(save_settings(d, s)); auto r = load_settings(d); CHECK(r.fx == s.fx); CHECK(r.look == s.look); CHECK(r.theme == "craciun"); }
TEST(theme_settings_bad_values) {
  TmpT t(R"({"version":1,"fx":{"amount":9,"volume":7,"snow":"da"}})"); auto r = load_settings(t.p); CHECK(r.fx.amount == 1); CHECK(r.fx.volume <= 1); CHECK(r.fx.snow); CHECK(!r.fx.holidays); }
TEST(theme_old_settings_have_no_surprise) { TmpT t(R"({"version":1,"theme":"sticla"})"); auto r = load_settings(t.p); CHECK(r.theme == "sticla"); CHECK(!r.fx.holidays); CHECK(active_theme(r, {2026, 12, 24}) == "sticla"); }
TEST(theme_pick_keeps_layout) {
  Day xmas{2026, 12, 23}, july{2027, 7, 1}; Settings s; s.widgets = default_layout(Therapy::Pens); auto w = s.widgets; auto al = s.alarms; pick_theme(s, "craciun", xmas); CHECK(s.theme == "craciun"); CHECK(s.widgets == w); CHECK(s.alarms == al);
  set_holidays(s, true, xmas); CHECK(s.theme == "sticla"); CHECK(active_theme(s, xmas) == "craciun"); CHECK(active_theme(s, july) == "sticla"); set_holidays(s, false, xmas); CHECK(active_theme(s, xmas) == "craciun");
  set_holidays(s, true, xmas); pick_theme(s, "sticla", xmas); CHECK(active_theme(s, xmas) == "sticla"); }
TEST(theme_christmas_widgets_only_on_request) {
  Settings s; s.widgets = default_layout(Therapy::Pens); auto w = s.widgets; CHECK(!has_christmas(s)); add_christmas(s, {0, 0, 1536, 912}); CHECK(s.widgets.size() == 4); CHECK(has_christmas(s)); add_christmas(s, {0, 0, 1536, 912}); CHECK(s.widgets.size() == 4);
  for (size_t i = 2; i < 4; ++i) { auto& r = s.widgets[i].rc; CHECK(r.x > 600 && r.x + r.w <= 1536 && r.y + r.h < 800); } remove_christmas(s); CHECK(s.widgets == w); s.widgets.clear(); add_christmas(s, {0, 0, 1536, 912}); remove_christmas(s); CHECK(!s.widgets.empty()); }
static bool overlap(RectI a, RectI b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
TEST(theme_christmas_widgets_find_free_place) {  // nu acoperă niciodată glicemia
  RectI area{0, 0, 1536, 960}; auto free = [&](const Settings& s) { for (size_t i = 0; i < s.widgets.size(); ++i) { auto& r = s.widgets[i].rc; CHECK(r.x >= 0 && r.y >= 0 && r.x + r.w <= 1536 && r.y + r.h <= 960); for (size_t j = 0; j < i; ++j) CHECK(!overlap(r, s.widgets[j].rc)); } };
  Settings s; Widget g = s.widgets.empty() ? Widget{} : s.widgets[0]; g.id = "glicemie"; g.rc = {976, 256, 560, 366}; Widget d = g; d.id = "detalii"; d.rc = {40, 432, 560, 110}; s.widgets = {g, d}; add_christmas(s, area); CHECK(s.widgets.size() == 4); CHECK(s.widgets[0].rc == g.rc); CHECK(s.widgets[1].rc == d.rc); free(s);
  s.widgets = {g}; s.widgets[0].rc = {0, 60, 1536, 800}; add_christmas(s, area); CHECK(s.widgets.size() == 3); }
TEST(theme_flowers_and_jungle) { auto f = find_theme("flori"), j = find_theme("jungla"); CHECK(f.id == "flori" && f.bright && f.falls == 2); CHECK(j.id == "jungla" && !j.bright && j.falls == 3); Settings s; for (auto& t : {f, j}) { auto x = fx_show(s, t, {}); CHECK(x.snow && !x.lights && !x.santa); FxState a; a.alarm = true; CHECK(!fx_show(s, t, a).any()); } auto n = night(f); CHECK(!n.bright && contrast(n.ink >> 8, 0x03070B) > 10 && contrast(n.ok >> 8, 0x03070B) > 7); CHECK(night(j).ink == j.ink); }
