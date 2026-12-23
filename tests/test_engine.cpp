// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "guard/engine.h"
#include <windows.h>
#include <fstream>
namespace fs = std::filesystem;
static const int64_t T0 = 1'790'000'000'000;  // un moment oarecare din 2026
struct Dir { fs::path p; Dir() { static int n = 0; p = fs::temp_directory_path() / ("dl_eng_" + std::to_string(GetTickCount64()) + "_" + std::to_string(n++)); } ~Dir() { std::error_code e; fs::remove_all(p, e); } };
struct Rig {
  Dir d; std::vector<Reading> data; bool online = true; int calls = 0; Engine e;
  explicit Rig(Settings s = {}) : e(s, History(d.p), [this](int64_t since) { ++calls; FetchResult r; if (!online) return r; r.status = FetchStatus::Ok; for (auto& x : data) if (x.t_ms >= since) r.readings.push_back(x); return r; }) {}
  void put(int v, double min) { data.push_back({T0 + at(min), v, Trend::Flat}); }
  Snapshot step(double min) { return e.step(T0 + at(min)); }
};
TEST(eng_reads_and_decides) { Rig r; r.put(120, -5); r.put(110, 0); auto s = r.step(0); CHECK(s.last24h.size() == 2); CHECK(s.delta == -10); CHECK(s.fresh == Freshness::Fresh); CHECK(s.source == FetchStatus::Ok); CHECK(s.alarm.kind == AlarmKind::None); }
TEST(eng_reads_every_30s) { Rig r; r.put(110, 0); r.step(0); r.step(0.25); CHECK(r.calls == 1); r.step(0.5); CHECK(r.calls == 2); }
TEST(eng_backs_off_on_error) { Rig r; r.online = false; r.step(0); CHECK(r.e.next_due_ms() == T0 + 5000); r.e.step(T0 + 5000); CHECK(r.e.next_due_ms() == T0 + 15000); r.e.step(T0 + 15000); CHECK(r.e.next_due_ms() == T0 + 35000); r.e.step(T0 + 35000); CHECK(r.e.next_due_ms() == T0 + 65000); }
TEST(eng_sleep_then_good_read) { Rig r; r.put(110, 0); r.step(0); r.e.on_resume(T0 + at(180)); r.online = false; CHECK(r.step(180).alarm.kind == AlarmKind::None); r.online = true; r.put(115, 180); auto s = r.e.step(T0 + at(180) + 5000); CHECK(s.alarm.kind == AlarmKind::None); CHECK(s.fresh == Freshness::Fresh); }
TEST(eng_sleep_without_network) { Rig r; r.put(110, 0); r.step(0); r.online = false; r.e.on_resume(T0 + at(180)); CHECK(r.step(180).alarm.kind == AlarmKind::None); CHECK(r.step(180.9).alarm.kind == AlarmKind::None); CHECK(r.step(181).alarm.kind == AlarmKind::NoData); }
TEST(eng_sleep_forgets_old_low) { Rig r; r.put(60, 0); CHECK(r.step(0).alarm.kind == AlarmKind::Low); r.online = false; r.e.on_resume(T0 + at(180)); auto s = r.step(180); CHECK(s.alarm.kind == AlarmKind::None); CHECK(!s.low); }
TEST(eng_restart_with_old_low) {
  Dir d; { History h(d.p); auto o = std::vector<Reading>{{T0 - at(120), 50, Trend::Flat}}; h.add(o); }
  Engine e({}, History(d.p), [](int64_t) { return FetchResult{}; }); e.step(T0); auto s = e.step(T0 + at(1)); CHECK(s.alarm.kind == AlarmKind::NoData); CHECK(s.last24h.size() == 1); CHECK(s.fresh == Freshness::Stale);
}
TEST(eng_no_duplicates_in_history) { Rig r; r.put(110, 0); r.step(0); r.step(1); r.step(2); int lines = 0; for (auto& f : fs::directory_iterator(r.d.p)) { std::ifstream i(f.path()); std::string l; while (std::getline(i, l)) ++lines; } CHECK(lines == 1); }
TEST(eng_history_late_reading_is_sorted) { Dir d; History h(d.p); auto a = std::vector<Reading>{{T0, 100, Trend::Flat}, {T0 + at(10), 110, Trend::Flat}}; h.add(a); auto b = std::vector<Reading>{{T0 + at(5), 105, Trend::Flat}}; h.add(b); auto v = h.since(T0); CHECK(v.size() == 3 && v[1].mgdl == 105); History g(d.p); CHECK(g.since(T0) == v); }
TEST(eng_clock_change_keeps_order) { Dir d; History h(d.p); int64_t z = 1'792'890'000'000; std::vector<Reading> v; for (int i = 0; i < 36; ++i) v.push_back({z + at(5 * i), 100 + i, Trend::Flat}); h.add(v); CHECK(h.since(z) == v); }
TEST(eng_history_two_months_and_90_days) { Dir d; History h(d.p); std::vector<Reading> v; for (int i = 130; i >= 0; i -= 10) v.push_back({T0 - at(1440.0 * i), 100, Trend::Flat}); h.add(v); History g(d.p); auto s = g.since(0); CHECK(!s.empty() && s.front().t_ms >= T0 - at(1440.0 * 122)); CHECK(g.since(T0 - at(1440.0 * 45)).size() == 5); }
TEST(eng_history_bad_line) { Dir d; { History h(d.p); h.add(std::vector<Reading>{{T0, 100, Trend::Flat}}); } for (auto& f : fs::directory_iterator(d.p)) std::ofstream(f.path(), std::ios::app) << "stricat,,\n12"; History g(d.p); CHECK(g.since(0).size() == 1); g.add(std::vector<Reading>{{T0 + at(5), 120, Trend::Flat}}); History k(d.p); CHECK(k.since(0).size() == 2); }
TEST(eng_reload_changes_alarm) { Rig r; r.put(75, 0); CHECK(r.step(0).alarm.kind == AlarmKind::None); Settings s; s.alarms.low.threshold = 80; r.e.reload(s); CHECK(r.e.step(T0 + 1000).alarm.kind == AlarmKind::Low); }
TEST(eng_low_help_flow) {
  Rig r; r.put(65, 0); auto s = r.step(0); CHECK(s.low && s.low->step == LowStep::TakeCarbs); r.e.apply({Command::TookCarbs}, T0); s = r.e.step(T0 + 1000); CHECK(s.low && s.low->step == LowStep::Waiting); CHECK(s.alarm.snoozed);
  r.put(66, 10); r.put(67, 15); s = r.step(15.1); CHECK(s.low && s.low->step == LowStep::TakeCarbs && s.low->round == 2); CHECK(!s.alarm.snoozed);
}
TEST(eng_low_help_done_then_gone) { Rig r; r.put(65, 0); r.step(0); r.e.apply({Command::TookCarbs}, T0); r.put(90, 15); auto s = r.step(15.1); CHECK(s.low && s.low->step == LowStep::Done); s = r.step(17.2); CHECK(!s.low); }
TEST(eng_low_timer_survives_quick_rise) { Rig r; r.put(65, 0); r.step(0); r.e.apply({Command::TookCarbs}, T0); r.put(80, 5); auto s = r.step(5.1); CHECK(s.alarm.kind == AlarmKind::None); CHECK(s.low && s.low->step == LowStep::Waiting); }
TEST(eng_background_fetch) {
  Dir d; Engine e(Settings{}, History(d.p), nullptr); auto a = e.begin_fetch(T0); CHECK(a.has_value()); CHECK(!e.begin_fetch(T0 + 40'000));
  CHECK(e.step(T0 + 1000).last24h.empty()); FetchResult r; r.status = FetchStatus::Ok; r.readings = {{T0, 101, Trend::Flat}}; e.finish_fetch(r, T0 + 2000);
  CHECK(e.step(T0 + 2000).last24h.size() == 1); CHECK(!e.begin_fetch(T0 + 10'000)); CHECK(e.begin_fetch(T0 + 32'000).has_value());
}
TEST(eng_background_fetch_old_address_ignored) {
  Dir d; Settings s; s.ns_url = "http://localhost:1"; Engine e(s, History(d.p), nullptr); e.begin_fetch(T0); s.ns_url = "http://localhost:2"; e.reload(s);
  FetchResult r; r.status = FetchStatus::Ok; r.readings = {{T0, 101, Trend::Flat}}; e.finish_fetch(r, T0 + 2000); CHECK(e.step(T0 + 2000).last24h.empty()); CHECK(e.begin_fetch(T0 + 2000).has_value());
}
