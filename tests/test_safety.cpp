// SPDX-License-Identifier: GPL-3.0-only
// Situațiile care pot face rău: ceas greșit, valori din viitor, „a trecut” spus prea devreme, mesaje care nu ajung.
#include "check.h"
#include "helpers.h"
#include "core/help_note.h"
#include "core/low_help.h"
#include "core/true_clock.h"
#include "guard/engine.h"
#include <fstream>
static constexpr int64_t T0 = 1'790'000'000'000, kDayMs = 86'400'000;
static int csv(const std::filesystem::path& d) { int n = 0; for (auto& x : std::filesystem::directory_iterator(d)) n += x.path().extension() == ".csv"; return n; }

// Laptop cu ceasul greșit, server cu ceasul bun; drumul e cel din paznic: ora din răspuns, apoi citirea, apoi alarma.
struct Skewed {
  TmpDir d; std::vector<Reading> data; TrueClock clock; Engine e; int64_t skew; bool tells = true; uint64_t boot = 5'000'000; int64_t now = 0;
  explicit Skewed(int64_t s) : e(Settings{}, History(d.p, T0 + s), nullptr), skew(s) {}
  Snapshot at_min(double m) {
    int64_t real = T0 + at(m), wall = real + skew; uint64_t tick = boot + uint64_t(at(m)); now = wall + clock.offset(wall, tick);
    if (auto since = e.begin_fetch(now)) { FetchResult r; r.status = FetchStatus::Ok; for (auto& x : data) if (x.t_ms >= *since && x.t_ms <= real) r.readings.push_back(x); if (tells) { r.server_ms = real; r.server_tick = tick; clock.heard(real, tick); auto was = now; now = wall + clock.offset(wall, tick); if (now != was) e.clock_moved(now - was, now); } e.finish_fetch(r, now); }
    return e.step(now);
  }
};
TEST(safe_wrong_laptop_clock) {
  for (int64_t skew : {at(-5), at(5), at(-60), at(60), -kDayMs, kDayMs}) {
    Skewed x(skew); for (int m = -240; m <= 0; m += 5) x.data.push_back({T0 + at(m), m > -30 ? 50 : 140, Trend::Flat});
    x.at_min(0); auto s = x.at_min(.6); CHECK(!s.last24h.empty() && s.last24h.back().mgdl == 50); CHECK(s.alarm.kind == AlarmKind::VeryLow); CHECK(s.fresh == Freshness::Fresh); CHECK(std::llabs(x.now - T0 - at(.6)) < 2000); }
  for (int64_t skew : {at(-5), at(5), at(-60), at(60), -kDayMs, kDayMs}) {  // telefonul a tăcut de 20 de minute: nicio oră greșită nu face valoarea nouă
    Skewed x(skew); for (int m = -240; m <= -20; m += 5) x.data.push_back({T0 + at(m), 140, Trend::Flat});
    x.at_min(0); auto s = x.at_min(2); CHECK(s.fresh == Freshness::Stale); CHECK(s.alarm.kind == AlarmKind::NoData); CHECK(!s.predict); }
}
TEST(safe_clock_unknown_is_never_new) {  // serverul nu spune ora, iar valorile sunt „din viitor”: nu știm cât sunt de vechi, deci nu le arătăm ca noi
  Skewed x(at(-60)); x.tells = false; for (int m = -240; m <= 0; m += 5) x.data.push_back({T0 + at(m), m > -30 ? 50 : 140, Trend::Flat});
  x.at_min(0); auto s = x.at_min(1.1); CHECK(s.clock == ClockState::Doubt); CHECK(s.fresh == Freshness::Stale); CHECK(freshness_of(s, x.now) == Freshness::Stale); CHECK(s.alarm.kind == AlarmKind::NoData); CHECK(!s.predict && !s.delta);
}
TEST(safe_true_clock) {
  TrueClock c; CHECK(c.offset(T0, 1000) == 0); c.heard(T0, 1000); CHECK(c.offset(T0 + 119'000, 1000) == 0); CHECK(c.offset(T0 - 3'600'000, 1000) == 3'600'000); CHECK(c.offset(T0 - 3'600'000 + 61'000, 61'000) == 3'600'000); CHECK(c.offset(T0 - 3'600'000 + 67'000, 61'000) == 3'600'000 - 7'000);  // merge cu cronometrul; sub 5 secunde nu se mai schimbă nimic
  CHECK(c.offset(T0 + 61'000, 61'000) == 0);  // ceasul a fost potrivit între timp
  CHECK(c.offset(T0 + 60'000 + 125'000, 61'000) == -125'000); CHECK(c.offset(T0 + 60'000 + 122'000, 61'000) == -125'000); CHECK(c.offset(T0 + 60'000 + 100'000, 61'000) == -100'000 || c.offset(T0 + 60'000 + 100'000, 61'000) == -125'000); CHECK(c.offset(T0 + 60'000 + 80'000, 61'000) == 0);  // nu oscilează la margine
}
TEST(safe_clock_fixed_keeps_snooze) {  // ceasul dat înapoi cu o oră nu are voie să lungească amânarea
  AlarmEngine a{AlarmConfig{}}; std::vector<Reading> h{{T0, 60, Trend::Flat}}; a.tick(h, T0); a.snooze(T0, 15); CHECK(a.tick(h, T0 + 1000).snoozed); a.clock_moved(-at(60)); std::vector<Reading> g{{T0 - at(60) + at(14), 60, Trend::Flat}}; CHECK(a.tick(g, T0 - at(60) + at(14)).snoozed); CHECK(!a.tick(g, T0 - at(60) + at(15.1)).snoozed);
  LowHelp l; l.start(T0); l.took_carbs(T0); l.clock_moved(-at(60)); CHECK(l.view(65, T0, true, true, T0 - at(60) + at(5)).seconds_left == 600);
}
TEST(safe_clock_back_still_reads) { TmpDir d; Engine e(Settings{}, History(d.p, T0), nullptr); e.begin_fetch(T0); FetchResult r; r.status = FetchStatus::Ok; e.finish_fetch(r, T0); CHECK(e.begin_fetch(T0 - kDayMs).has_value()); }

TEST(safe_one_value_from_the_future) {
  TmpDir d; { History h(d.p, T0); std::vector<Reading> v; for (int k = 120; k > 0; --k) v.push_back({T0 - k * kDayMs, 120, Trend::Flat}); h.add(v, T0); } int before = csv(d.p);
  FetchResult r; r.status = FetchStatus::Ok; for (int m = 60; m >= 0; m -= 5) r.readings.push_back({T0 - at(m), 50, Trend::Flat}); r.readings.push_back({T0 + 3650 * kDayMs, 100, Trend::Flat}); int64_t asked = 0;
  Engine e(Settings{}, History(d.p, T0), [&](int64_t since) { asked = since; return r; }); e.step(T0); auto s = e.step(T0 + at(1)); e.step(T0 + at(2)); CHECK(s.last24h.size() >= 13); CHECK(s.alarm.kind == AlarmKind::VeryLow); CHECK(s.clock == ClockState::Good); CHECK(asked <= T0 + at(2)); CHECK(csv(d.p) == before);
}
TEST(safe_future_values_saved_by_an_older_version) {  // fișierele scrise de versiunile dinainte pot avea deja o astfel de valoare
  TmpDir d; { History h(d.p, T0); std::vector<Reading> v; for (int m = 60; m >= 0; m -= 5) v.push_back({T0 - at(m), 120, Trend::Flat}); h.add(v, T0); }
  std::ofstream(d.p / "2036-09.csv") << (T0 + 3650 * kDayMs) << ",100,3\n"; std::ofstream(d.p / "2036-10.csv") << (T0 + 3680 * kDayMs) << ",100,3\n"; History h(d.p, T0); CHECK(h.recent().size() == 13); CHECK(!h.recent().empty() && h.recent().back().t_ms == T0);
}

// Pașii 15-15
TEST(safe_done_needs_a_value_measured_after) {
  LowHelp l; l.start(T0); l.took_carbs(T0); CHECK(l.view(72, T0 + at(6), true, false, T0 + at(15.1)).step == LowStep::Recheck); CHECK(l.view(76, T0 + at(14), true, false, T0 + at(16)).step == LowStep::Recheck); CHECK(l.view(76, T0 + at(16), true, false, T0 + at(16.5)).step == LowStep::Done);
}
TEST(safe_done_never_with_the_alarm_on) {
  TmpDir d; FetchResult r; r.status = FetchStatus::Ok; Engine e(Settings{}, History(d.p, T0), [&](int64_t) { return r; }); auto put = [&](int m, int v) { r.readings.push_back({T0 + at(m), v, Trend::Flat}); }; Snapshot s; put(0, 65); s = e.step(T0); e.apply({Command::TookCarbs}, T0); bool both = false, done = false;
  for (int t = 1; t < 27 * 60; ++t) { if (t == 300) put(5, 68); if (t == 600) put(10, 71); if (t == 900) put(15, 72); if (t == 1500) put(25, 84); s = e.step(T0 + t * 1000ll); bool low = s.alarm.kind == AlarmKind::Low || s.alarm.kind == AlarmKind::VeryLow, end = s.low && s.low->step == LowStep::Done; both |= low && end; done |= end; if (t < 1500) CHECK(!end); }
  CHECK(!both); CHECK(done);
}
TEST(safe_still_low_does_not_wait) { LowHelp l; l.start(T0); l.took_carbs(T0); auto v = l.view(50, T0 + at(12), true, true, T0 + at(15)); CHECK(v.step == LowStep::TakeCarbs && v.round == 2 && v.urgent); }

// Mesajul automat de ajutor, cu motorul de alarme adevărat
struct Watch {
  Settings s; AlarmEngine a; HelpWatch w; std::vector<Reading> h; int send = 0, clear = 0; bool arrives = true; AlarmState st; std::vector<int> when, over;
  explicit Watch(int low_at = 70) : a([&] { AlarmConfig c; c.low.threshold = low_at; return c; }()) { s.help.agreed = s.help.automatic = true; s.help.by = HelpBy::Ntfy; s.help.topic = "glyco-proba-proba-proba"; s.help.wait_min = 5; s.alarms.low.threshold = low_at; }
  void put(double m, int v) { h.push_back({T0 + at(m), v, Trend::Flat}); }
  void run(double from, double to) { for (int64_t t = at(from); t < at(to); t += 1000) { int64_t now = T0 + t; Snapshot q; q.last24h = h; q.alarm = st = a.tick(h, now); auto act = w.step(help_sight(q, now), s, 9'000'000 + t); if (act == HelpWatch::Act::None) continue; (act == HelpWatch::Act::Send ? send : clear)++; (act == HelpWatch::Act::Send ? when : over).push_back(int(t / 60'000)); w.answer(arrives, 9'000'000 + t + 500); } }
};
TEST(safe_help_68_72_75) { Watch x; x.put(0, 68); x.run(0, 10); x.put(10, 72); x.run(10, 15); CHECK(x.st.kind == AlarmKind::Low); CHECK(x.send == 1 && x.clear == 0); x.put(15, 75); x.run(15, 20); CHECK(x.clear == 0); x.put(20, 76); x.run(20, 40); CHECK(x.send == 1); CHECK(x.clear == 1); CHECK(x.over == std::vector<int>({20})); }
TEST(safe_help_hour_at_72) { Watch x; x.put(0, 68); x.run(0, 10); for (int m = 10; m < 70; m += 5) { x.put(m, 72); x.run(m, m + 5); } CHECK(x.send == 3); CHECK(x.clear == 0); }
TEST(safe_help_low_set_to_80) { Watch x(80); for (int m = 0; m < 60; m += 5) { x.put(m, 76); x.run(m, m + 5); } CHECK(x.send == 3); CHECK(x.clear == 0); }
TEST(safe_help_old_value_is_not_well) { Watch x; x.put(0, 60); x.run(0, 7); CHECK(x.send == 1); x.put(1, 90); x.put(2, 95); x.run(13, 16.9); CHECK(x.clear == 0); }  // au ajuns târziu, cu peste 10 minute vechime
TEST(safe_help_one_minute_sensor) { Watch x; x.put(0, 60); x.run(0, 6); CHECK(x.send == 1); for (int m = 6; m < 14; ++m) { x.put(m, 90); x.run(m, m + 1); } CHECK(x.over == std::vector<int>({10})); }  // două valori la un minut nu ajung
TEST(safe_help_bounce) { Watch x; x.put(0, 60); x.run(0, 6); for (auto [m, v] : {std::pair{6, 78}, {11, 66}, {16, 79}, {21, 65}, {26, 80}, {31, 82}}) { x.put(m, v); x.run(m, m + 5); } CHECK(x.clear == 1); CHECK(x.over == std::vector<int>({31})); CHECK(x.send <= 3); }  // sare în jurul pragului: un singur „a trecut”, la sfârșit
TEST(safe_help_new_low_is_a_new_episode) { Watch x; x.put(0, 60); for (int m = 5; m <= 40; m += 5) x.put(m, 60); x.h.resize(1); for (int m = 0; m < 40; m += 5) { if (m) x.put(m, 60); x.run(m, m + 5); } CHECK(x.send == 3); x.put(40, 95); x.run(40, 45); x.put(45, 96); x.run(45, 50); CHECK(x.clear == 1); for (int m = 50; m < 60; m += 5) { x.put(m, 60); x.run(m, m + 5); } CHECK(x.send == 4); }
TEST(safe_help_that_does_not_arrive) {
  Watch x; x.arrives = false; for (int m = 0; m < 20; m += 5) { x.put(m, 60); x.run(m, m + 5); } CHECK(x.when.size() >= 3 && x.when[0] == 5 && x.when[1] == 6 && x.when[2] == 8); CHECK(x.w.sent() == 0);  // reîncearcă repede, nu după un sfert de oră
  x.put(20, 95); x.run(20, 25); x.put(25, 96); x.run(25, 35); CHECK(x.clear == 0);  // nu anunțăm „a trecut” pe cineva care nu a fost chemat
  Watch y; y.put(0, 60); y.run(0, 6); CHECK(y.send == 1); y.arrives = false; y.put(6, 95); y.run(6, 11); y.put(11, 96); y.run(11, 12.5); CHECK(y.clear >= 1); y.arrives = true; y.run(12.5, 18); int n = y.clear; y.put(18, 97); y.run(18, 25); CHECK(y.clear == n);  // „a trecut” se repetă până ajunge, apoi tace
}
TEST(safe_help_no_answer_from_the_sender) { Watch x; x.put(0, 60); HelpWatch w; Snapshot q; q.alarm.kind = AlarmKind::Low; q.alarm.stage = 3; q.last24h = {{T0, 60, Trend::Flat}}; int n = 0; for (int t = 0; t < 12 * 60; ++t) { q.last24h[0].t_ms = T0 + t * 1000ll; n += w.step(help_sight(q, T0 + t * 1000ll), x.s, 1 + t * 1000ll) == HelpWatch::Act::Send; } CHECK(n >= 2); }
