// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/bar_window.h"
#include "app/launcher.h"
#include "core/recent.h"
#include <fstream>
TEST(recent_newest_first_and_kept) { TmpDir d; { Recent r(d.p / "r.txt"); CHECK(r.touch({L"Știri", L"a"})); CHECK(r.touch({L"B", L"b"})); CHECK(!r.touch({L"B", L"b"})); CHECK(r.touch({L"Știri", L"a"})); CHECK(r.items().size() == 2 && r.items()[0].name == L"Știri"); CHECK(!r.touch({L"", L"x"})); CHECK(!r.touch({L"x\ty", L"z"})); r.save(); } Recent q(d.p / "r.txt"); q.load(); CHECK(q.items().size() == 2); CHECK(q.items()[0] == Used{L"Știri", L"a"}); for (int i = 0; i < 40; ++i) q.touch({L"p" + std::to_wstring(i), L"t" + std::to_wstring(i)}); CHECK(q.items().size() == Recent::kMax); q.clear(); Recent z(d.p / "r.txt"); z.load(); CHECK(z.items().empty()); }
TEST(recent_broken_file) { TmpDir d; std::ofstream(d.p / "r.txt", std::ios::binary) << "fara tab\n\t\nbun\tx\n" << std::string(5000, 'q') << "\ty\n"; Recent r(d.p / "r.txt"); r.load(); CHECK(r.items().size() == 1 && r.items()[0].name == L"bun"); }
static std::vector<LaunchApp> apps(int n) { std::vector<LaunchApp> v; for (int i = 0; i < n; ++i) v.push_back({L"Program " + std::to_wstring(i), L"shell:AppsFolder\\t" + std::to_wstring(i), LaunchCat::Tools}); return v; }
TEST(recent_first_row_in_launcher) {
  LaunchView v(1536, 960); v.apps(apps(60)); int before = int(v.count()); v.recent({{L"Program 9", L"altfel scris"}, {L"alt nume", L"shell:AppsFolder\\t4"}, {L"nu mai e", L"zz"}}); CHECK(int(v.count()) == before + 7); CHECK(v.app(0) && v.app(0)->name == L"Program 9"); CHECK(v.app(1) && v.app(1)->name == L"Program 4"); CHECK(!v.app(2) && !v.app(6)); CHECK(v.app(7) && v.app(7)->name == L"Program 0");
  v.move(1, 0); CHECK(v.selected() == v.app(0)); v.move(1, 0); v.move(1, 0); CHECK(v.selected() == v.app(7)); v.move(-1, 0); CHECK(v.selected() == v.app(1)); v.move(0, 1); CHECK(v.selected() == v.app(8)); for (auto& t : v.on_page()) CHECK(!t.empty());
  v.type(L"program 3"); CHECK(v.app(0) && v.app(0)->name.starts_with(L"Program 3")); v.clear(); CHECK(v.app(0)->name == L"Program 9"); v.category(LaunchCat::Tools); CHECK(v.app(0)->name == L"Program 0"); v.category(LaunchCat::All); v.recent({}); CHECK(int(v.count()) == before); }
TEST(recent_pin_goes_where_dropped) { CHECK(insert_slot({10, 60, 110}, 5) == 0); CHECK(insert_slot({10, 60, 110}, 30) == 1); CHECK(insert_slot({10, 60, 110}, 70) == 2); CHECK(insert_slot({10, 60, 110}, 900) == 3); CHECK(insert_slot({}, 50) == 0); std::vector<Pin> p{{L"a", L"a"}, {L"b", L"b"}, {L"c", L"c"}}; auto name = [&] { std::wstring s; for (auto& x : p) s += x.name; return s; }; place_pin(p, {L"n", L"n"}, 1); CHECK(name() == L"anbc"); place_pin(p, {L"a", L"a"}, 4); CHECK(name() == L"nbca"); place_pin(p, {L"c", L"c"}, 0); CHECK(name() == L"cnba"); place_pin(p, {L"z", L"z"}, 99); CHECK(name() == L"cnbaz"); }
