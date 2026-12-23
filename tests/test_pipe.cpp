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
