// SPDX-License-Identifier: GPL-3.0-only
#include "helpers.h"
#include "check.h"
#include "core/settings.h"
#include <fstream>
#include <set>
#include <windows.h>
namespace fs = std::filesystem;
struct Tmp { fs::path p; Tmp() { static int n = 0; p = fs::temp_directory_path() / ("dl_test_" + std::to_string(GetTickCount64()) + "_" + std::to_string(n++)); fs::create_directories(p); } ~Tmp() { std::error_code e; fs::remove_all(p, e); } };
static Settings sample() {
  Settings s; s.therapy = Therapy::Pump; s.mmol = true; s.target_lo = 75; s.alarms.low.threshold = 72; s.alarms.volume = 0.5f; s.ns_url = "https://exemplu.test"; s.setup_done = true;
  s.widgets = default_layout(Therapy::Pump); s.widgets[0].rc = {-20, 30, 500, 300}; s.widgets[0].pieces[0].opt["text"] = "ăîșț \"x\""; return s;
}
TEST(settings_round_trip) { Tmp t; auto s = sample(); CHECK(save_settings(t.p, s)); CHECK(load_settings(t.p) == s); }
TEST(settings_missing_gives_default) { Tmp t; auto s = load_settings(t.p); CHECK(s.alarms == AlarmConfig{}); CHECK(!s.setup_done); CHECK(!s.widgets.empty()); }
TEST(settings_broken_uses_last_good) {
  Tmp t; auto s = sample(); save_settings(t.p, s); s.target_hi = 170; save_settings(t.p, s);
  auto f = t.p / "settings.json"; fs::resize_file(f, fs::file_size(f) / 2); auto r = load_settings(t.p); CHECK(r.target_hi == 170); CHECK(r.ns_url == s.ns_url);
}
TEST(settings_keeps_ten_copies) { Tmp t; auto s = sample(); for (int i = 0; i < 12; ++i) { s.target_hi = 160 + i; save_settings(t.p, s); } int n = 0; for (auto& e : fs::directory_iterator(t.p / "copii")) { (void)e; ++n; } CHECK(n == 10); }
TEST(settings_bad_numbers_are_repaired) {
  Tmp t; std::ofstream(t.p / "settings.json") << R"({"version":1,"alarms":{"very_low":{"on":true,"threshold":-5,"sound":true,"snooze_min":9999},"volume":40}})";
  auto s = load_settings(t.p); CHECK(s.alarms.very_low.threshold == 54); CHECK(s.alarms.very_low.snooze_min == 15); CHECK(s.alarms.volume <= 1.0f); CHECK(!s.widgets.empty());
}
TEST(export_has_no_private_data) { auto e = export_layout(sample()); CHECK(e.find("exemplu") == std::string::npos); CHECK(e.find("alarms") == std::string::npos); CHECK(e.find("widgets") != std::string::npos); }
TEST(import_brings_only_layout) { auto a = sample(); Settings b; b.ns_url = "https://altul.test"; b.alarms.low.threshold = 80; CHECK(import_layout(b, export_layout(a))); CHECK(b.widgets == a.widgets); CHECK(b.ns_url == "https://altul.test"); CHECK(b.alarms.low.threshold == 80); CHECK(!import_layout(b, "stricat")); CHECK(b.widgets == a.widgets); }
TEST(confirm_only_for_dangerous) {
  auto a = sample(), b = a; b.widgets[0].rc.x += 5; CHECK(!needs_confirm(a, b)); b = a; b.alarms.very_low.on = false; CHECK(needs_confirm(a, b)); CHECK(!needs_confirm(b, a));
  b = a; b.hide_stale_warning = true; CHECK(needs_confirm(a, b)); b = a; b.alarms.very_low.sound = false; CHECK(needs_confirm(a, b));
}
TEST(layout_none_has_no_insulin) {
  std::set<PieceKind> bad{PieceKind::Iob, PieceKind::LastDose, PieceKind::Basal, PieceKind::Reservoir, PieceKind::InsulinAge, PieceKind::CannulaAge};
  for (auto& w : default_layout(Therapy::None)) for (auto& p : w.pieces) CHECK(!bad.count(p.kind));
}
TEST(layout_pieces_do_not_overlap) {
  for (auto t : {Therapy::Pens, Therapy::Pump, Therapy::None}) for (auto& w : default_layout(t)) for (size_t i = 0; i < w.pieces.size(); ++i) {
    auto a = w.pieces[i].rc; CHECK(a.x >= 0 && a.y >= 0 && a.x + a.w <= 1.001f && a.y + a.h <= 1.001f);
    for (size_t j = i + 1; j < w.pieces.size(); ++j) { auto b = w.pieces[j].rc; bool over = a.x < b.x + b.w - .001f && b.x < a.x + a.w - .001f && a.y < b.y + b.h - .001f && b.y < a.y + a.h - .001f; CHECK(!over); } }
}
TEST(theme_unknown_is_main) { CHECK(find_theme("nu-exista").id == "sticla"); }
TEST(settings_bar_and_notch_kept) {
  Tmp q; auto d = q.p; Settings s; s.widgets = default_layout(Therapy::Pens); s.widgets[0].locked = true; auto& b = s.bar; b.hide_taskbar = b.magnify = b.start = false; b.discreet = true; b.hide = BarHide::Never; b.icon = 40; b.glass = "mat"; b.left = {BarItem::Clock}; b.right = {BarItem::Glucose, BarItem::Disk}; b.pins_ready = true; b.pins = {{L"Muzică", L"C:\\Muzică\\a.exe"}, {L"Poză", L"shell:AppsFolder\\X!App"}};
  auto& n = s.notch; n.hover = n.clipboard = n.wifi = false; n.over = NotchOver::Hidden; n.timer_min = 40; n.tabs = {NotchTab::Control, NotchTab::Now}; s.assistant = {false, true, "Ana", "http://localhost:9000/x"}; CHECK(save_settings(d, s)); CHECK(load_settings(d) == s);
}
TEST(settings_from_stage_1_get_defaults) { Tmp q; auto d = q.p; std::ofstream(d / "settings.json") << R"({"version":1,"therapy":0,"widgets":[{"id":"glicemie","x":10,"y":20,"w":300,"h":200,"pieces":[{"kind":"value","x":0,"y":0,"w":1,"h":1}]}]})"; auto s = load_settings(d); CHECK(s.widgets[0].rc.x == 10); CHECK(!s.widgets[0].locked); CHECK(s.bar == BarSettings{}); CHECK(s.notch == NotchSettings{}); CHECK(s.assistant == AssistantSettings{}); }
TEST(settings_bad_bar_values_repaired) { Tmp q; auto d = q.p; std::ofstream(d / "settings.json") << R"({"version":1,"bar":{"icon":900,"hide":77,"glass":"x","left":["glucose","glucose","nimic",5],"right":["glucose","clock"],"pins":[{"name":"a"},{"name":5,"target":"c"},7]},"notch":{"over":9,"timer_min":-3,"tabs":["now","now","zz"]},"assistant":{"on":true,"url":"https://evil.example"}})"; auto s = load_settings(d); CHECK(s.bar.icon == 64); CHECK(s.bar.hide == BarHide::Always); CHECK(s.bar.glass == "clar"); CHECK(s.bar.left == std::vector{BarItem::Glucose}); CHECK(s.bar.right == std::vector{BarItem::Clock}); CHECK(s.bar.pins.size() == 1); CHECK(s.notch.over == NotchOver::Small); CHECK(s.notch.timer_min == 5); CHECK(s.notch.tabs == std::vector{NotchTab::Now}); CHECK(s.assistant.url == AssistantSettings{}.url); }
TEST(settings_assistant_only_local) { CHECK(local_address("http://127.0.0.1:9000")); CHECK(local_address("http://localhost:80/x")); CHECK(local_address("http://[::1]:1")); CHECK(!local_address("http://127.0.0.1.evil.com")); CHECK(!local_address("http://localhost@evil.com")); CHECK(!local_address("https://site.ro")); CHECK(!local_address("file:///c:/x")); CHECK(!local_address("")); }
TEST(settings_old_file_gets_theme_icons_and_clean_desk) {
  TmpDir t; Settings s; s.widgets = default_layout(Therapy::Pens); s.look.icons = "cristal"; s.look.tiles = false; s.desk.on = true; s.target_hi = 170; s.version = 1; CHECK(save_settings(t.p, s)); auto r = load_settings(t.p); CHECK(r.version == 7 && r.look.icons.empty() && r.look.tiles && !r.desk.on && r.desk.hide && r.desk.button); CHECK(r.target_hi == 170);
  r.look.icons = "cristal"; r.desk.on = true; CHECK(save_settings(t.p, r)); auto q = load_settings(t.p); CHECK(q.look.icons == "cristal" && q.desk.on); }  // o singură dată: ce alege omul după aceea rămâne
TEST(settings_new_switches_saved) { TmpDir t; Settings s; s.widgets = default_layout(Therapy::Pens); s.notch.clock = false; s.notch.soon = false; s.terms = 3; s.setup_step = 7; s.top.along = false; s.desk.button = false; CHECK(save_settings(t.p, s)); auto r = load_settings(t.p); CHECK(r.terms == 3 && r.setup_step == 7); CHECK(!r.notch.clock && !r.notch.soon && !r.top.along && !r.desk.button); }
TEST(settings_last_dose_joins_the_bar_once) { TmpDir t; Settings s; s.widgets = default_layout(Therapy::Pens); s.bar.left = {BarItem::Glucose, BarItem::InRange, BarItem::Iob, BarItem::SensorAge}; CHECK(save_settings(t.p, s)); CHECK(load_settings(t.p).bar.left == s.bar.left); std::string x; { std::ifstream f(t.p / "settings.json", std::ios::binary); x.assign(std::istreambuf_iterator<char>(f), {}); } auto at = x.find("\"version\":7"); CHECK(at != x.npos); x.replace(at, 11, "\"version\":2"); { std::ofstream f(t.p / "settings.json", std::ios::binary); f << x; } auto n = load_settings(t.p).bar.left; CHECK(n == std::vector<BarItem>({BarItem::Glucose, BarItem::InRange, BarItem::Iob, BarItem::LastDose, BarItem::SensorAge})); }
TEST(settings_our_names_follow_the_language) { TmpDir t; Settings s; s.widgets = default_layout(Therapy::Pens); bool en = speak_english(); s.assistant.name = default_assistant(!en); s.kids.stars = default_stars(!en); CHECK(save_settings(t.p, s)); auto a = load_settings(t.p); CHECK(a.assistant.name == default_assistant(en) && a.kids.stars == default_stars(en)); s.assistant.name = "Ana"; s.kids.stars = {"a", "b", "c", "d", "e"}; CHECK(save_settings(t.p, s)); a = load_settings(t.p); CHECK(a.assistant.name == "Ana" && a.kids.stars[0] == "a"); }
TEST(settings_bars_come_only_with_the_mouse) {  // regula cerută de Dan: pui mouse-ul, apar; îl iei, se ascund. Cine avea regula de la început o primește o singură dată
  CHECK(BarSettings{}.hide == BarHide::Always); TmpDir t; auto old = [&](BarHide h, int v) { Settings s; s.widgets = default_layout(Therapy::Pens); s.bar.hide = h; s.version = v; CHECK(save_settings(t.p, s)); return load_settings(t.p).bar.hide; };
  CHECK(old(BarHide::Smart, 4) == BarHide::Always); CHECK(old(BarHide::Never, 4) == BarHide::Never); CHECK(old(BarHide::Smart, 5) == BarHide::Smart); CHECK(old(BarHide::Never, 5) == BarHide::Never); }
