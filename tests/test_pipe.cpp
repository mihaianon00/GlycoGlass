// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/pipe_client.h"
#include "guard/pipe_server.h"
#include <windows.h>
#include <atomic>
static Snapshot sample() {
  Snapshot s; s.last24h = {{1'790'000'000'123, 142, Trend::Flat}, {1'790'000'300'123, 138, Trend::FortyFiveDown}}; s.fresh = Freshness::Aging; s.delta = -4; s.extras.iob_u = 2.15; s.extras.sensor_ms = 1'789'000'000'000;
  s.source = FetchStatus::SecretRejected; s.alarm = {AlarmKind::Low, 2, 1'790'000'000'000, true}; s.low = LowView{LowStep::Waiting, 600, 2, true}; s.demo = true; return s;
}
static bool same(const Snapshot& a, const Snapshot& b) { return a.last24h == b.last24h && a.fresh == b.fresh && a.delta == b.delta && a.predict == b.predict && a.extras == b.extras && a.source == b.source && a.alarm.kind == b.alarm.kind && a.alarm.stage == b.alarm.stage && a.alarm.since_ms == b.alarm.since_ms && a.alarm.snoozed == b.alarm.snoozed && a.low == b.low && a.demo == b.demo; }
template <class F> static bool wait_for(F f, int ms = 5000) { for (int i = 0; i < ms / 10; ++i) { if (f()) return true; Sleep(10); } return f(); }
static std::wstring name() { static int n = 0; return L"\\\\.\\pipe\\dl-test-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(n++); }
TEST(pipe_codec) { auto s = sample(); auto d = decode_snapshot(encode(s)); CHECK(d && same(*d, s)); CHECK(encode(s).find('\n') == std::string::npos); Snapshot e; auto x = decode_snapshot(encode(e)); CHECK(x && same(*x, e)); }
TEST(pipe_codec_commands) { for (auto k : {Command::Snooze, Command::TookCarbs, Command::ReloadSettings, Command::Quit}) { auto c = decode_command(encode(Command{k})); CHECK(c && c->kind == k); } CHECK(!decode_command("{\"cmd\":\"sterge\"}")); CHECK(!decode_command("x")); CHECK(!decode_command("{}")); CHECK(!decode_snapshot("{}")); CHECK(!decode_snapshot("[1]")); }
TEST(pipe_codec_full_day_fits) { Snapshot s; for (int i = 0; i < 1500; ++i) s.last24h.push_back({1'790'000'000'000 + i * 60'000, 100 + i % 200, Trend::Flat}); CHECK(encode(s).size() < kMaxMessage / 2); }
TEST(pipe_line_too_long_is_skipped) { LineReader r; int n = 0; std::string last; auto f = [&](const std::string& l) { ++n; last = l; }; r.feed(std::string(kMaxMessage + 10, 'x'), f); r.feed("\nbun\n", f); CHECK(n == 1 && last == "bun"); }
TEST(pipe_two_clients_and_command) {
  auto nm = name(); std::atomic<int> cmd{-1}, a{0}, b{0}; PipeServer s(nm, [&](Command c) { cmd = c.kind; }); CHECK(s.ok());
  PipeClient c1(nm), c2(nm); c1.on_snapshot([&](const Snapshot& x) { a = int(x.last24h.size()); }); c2.on_snapshot([&](const Snapshot& x) { b = int(x.last24h.size()); });
  s.broadcast(encode(sample())); CHECK(wait_for([&] { return a == 2 && b == 2; })); c2.send({Command::Snooze}); CHECK(wait_for([&] { return cmd == Command::Snooze; }));
}
TEST(pipe_bad_message_keeps_channel) {
  auto nm = name(); std::atomic<int> n{0}; PipeServer s(nm, [&](Command) { ++n; });
  HANDLE h = INVALID_HANDLE_VALUE; wait_for([&] { h = CreateFileW(nm.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr); return h != INVALID_HANDLE_VALUE; });
  std::string m = "prostii\n" + std::string(kMaxMessage + 5, 'y') + "\n" + encode(Command{Command::Snooze}) + "\n"; DWORD w; CHECK(WriteFile(h, m.data(), DWORD(m.size()), &w, nullptr)); CHECK(wait_for([&] { return n == 1; })); CloseHandle(h);
}
TEST(pipe_client_reconnects) {
  auto nm = name(); std::atomic<int> n{0}; auto s = std::make_unique<PipeServer>(nm, [](Command) {}); PipeClient c(nm); c.on_snapshot([&](const Snapshot&) { ++n; }); s->broadcast(encode(sample())); CHECK(wait_for([&] { return n == 1; }));
  s.reset(); CHECK(wait_for([&] { return !c.connected(); })); s = std::make_unique<PipeServer>(nm, [](Command) {}); s->broadcast(encode(sample())); CHECK(wait_for([&] { return n >= 2; }));
}
static HANDLE stuck(const std::wstring& n) { HANDLE h = INVALID_HANDLE_VALUE; wait_for([&] { h = CreateFileW(n.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr); return h != INVALID_HANDLE_VALUE; }); return h; }  // se leagă și nu citește niciodată
static double clock_ms() { LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return 1000. * double(c.QuadPart) / double(f.QuadPart); }
static std::string whole_day() { Snapshot s; for (int i = 0; i < 1440; ++i) s.last24h.push_back({1'790'000'000'000 + i * 60'000ll, 100 + i % 90, Trend::Flat}); return encode(s); }
TEST(pipe_blocked_clients_never_hold_the_alarm) {
  auto day = whole_day(); for (int n : {1, 7, 8}) { auto nm = name(); PipeServer s(nm, [](Command) {}); std::vector<HANDLE> c; for (int i = 0; i < n; ++i) c.push_back(stuck(nm)); double worst = 0; for (int k = 0; k < 60; ++k) { double a = clock_ms(); s.broadcast(day); worst = std::max(worst, clock_ms() - a); Sleep(5); } std::printf("  %d clienti blocati: cea mai lunga trimitere %.2f ms\n", n, worst); CHECK(worst < 50); for (auto h : c) CloseHandle(h); }
}
TEST(pipe_good_client_next_to_blocked_ones) {
  auto nm = name(); PipeServer s(nm, [](Command) {}); std::vector<HANDLE> bad; for (int i = 0; i < 6; ++i) bad.push_back(stuck(nm)); std::atomic<int> got{0}, last{0}; PipeClient good(nm); good.on_snapshot([&](const Snapshot& x) { ++got; last = x.delta.value_or(0); });
  CHECK(wait_for([&] { return good.connected(); })); for (int k = 1; k <= 20; ++k) { Snapshot q; q.delta = k; s.broadcast(encode(q)); Sleep(30); } CHECK(wait_for([&] { return last == 20; })); CHECK(got >= 15); for (auto h : bad) CloseHandle(h);
}
TEST(pipe_blocked_client_is_let_go) { auto nm = name(); PipeServer s(nm, [](Command) {}); auto day = whole_day(); std::vector<HANDLE> c; for (int i = 0; i < 8; ++i) c.push_back(stuck(nm)); for (int k = 0; k < 4; ++k) { s.broadcast(day); Sleep(30); } std::atomic<int> n{0}; PipeClient late(nm); late.on_snapshot([&](const Snapshot&) { ++n; }); CHECK(wait_for([&] { return n > 0; }, 8000)); for (auto h : c) CloseHandle(h); }  // toate locurile erau ocupate de clienți blocați
TEST(pipe_slow_client_gets_the_latest) {
  auto nm = name(); PipeServer s(nm, [](Command) {}); HANDLE h = stuck(nm); auto day = whole_day(); double worst = 0; for (int k = 0; k < 10; ++k) { double a = clock_ms(); s.broadcast(day); worst = std::max(worst, clock_ms() - a); } Snapshot q; q.delta = 77; s.broadcast(encode(q)); CHECK(worst < 50);
  LineReader r; int seen = 0; char b[65536]; DWORD n; for (int k = 0; k < 400 && seen != 77; ++k) { DWORD can = 0; if (!PeekNamedPipe(h, nullptr, 0, nullptr, &can, nullptr)) break; if (!can) { Sleep(10); continue; } if (!ReadFile(h, b, sizeof b, &n, nullptr)) break; r.feed({b, n}, [&](const std::string& l) { if (auto x = decode_snapshot(l)) seen = x->delta.value_or(0); }); } CHECK(seen == 77); CloseHandle(h);
}
TEST(pipe_codec_clock) { Snapshot s; s.clock = ClockState::Fixed; s.clock_off = -3'600'000; auto d = decode_snapshot(encode(s)); CHECK(d && d->clock == ClockState::Fixed && d->clock_off == -3'600'000); }
TEST(pipe_server_stops_with_blocked_clients) { auto a = GetTickCount64(); { auto nm = name(); PipeServer s(nm, [](Command) {}); HANDLE h = stuck(nm); s.broadcast(whole_day()); Sleep(30); (void)h; } CHECK(GetTickCount64() - a < 3000); }
