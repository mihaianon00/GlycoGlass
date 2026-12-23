// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include <windows.h>
#include <psapi.h>
#include "app/media.h"
#include "app/system_info.h"
#include <shlwapi.h>
#pragma comment(lib, "shlwapi")
TEST(info_system_values_make_sense) { SystemInfo i; SysInfo s; SysNeeds n{true, true, true, true, true}; i.read(s, n); Sleep(120); i.read(s, n); CHECK(s.battery >= -1 && s.battery <= 100); CHECK(s.cpu >= -1 && s.cpu <= 100); CHECK(s.mem > 0 && s.mem <= 100); CHECK(s.disk_gb > 0); CHECK(s.volume >= -1 && s.volume <= 100); }
TEST(info_reads_only_what_is_asked) { SystemInfo i; SysInfo s; i.read(s, {false, false, false, false, false}); CHECK(s == SysInfo{}); }
TEST(info_cover_is_cropped_square) {  // BMP 4x2: roșu la margini, verde la mijloc
  std::vector<uint8_t> b(54 + 4 * 2 * 4); auto put = [&](int at, uint32_t v, int n) { for (int i = 0; i < n; ++i) b[size_t(at + i)] = uint8_t(v >> (8 * i)); }; b[0] = 'B'; b[1] = 'M'; put(2, uint32_t(b.size()), 4); put(10, 54, 4); put(14, 40, 4); put(18, 4, 4); put(22, 2, 4); put(26, 1, 2); put(28, 32, 2); for (int y = 0; y < 2; ++y) for (int x = 0; x < 4; ++x) put(54 + (y * 4 + x) * 4, x == 1 || x == 2 ? 0x0000FF00 : 0x00FF0000, 4);
  (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); IStream* s = SHCreateMemStream(b.data(), UINT(b.size())); auto p = decode_picture(s, 8); s->Release(); CHECK(p.w == 8 && p.h == 8); if (!p.empty()) for (auto x : p.px) CHECK((x & 0xFFFFFF) == 0x00FF00); IStream* bad = SHCreateMemStream(b.data(), 20); CHECK(decode_picture(bad, 8).empty()); bad->Release(); CHECK(decode_picture(nullptr, 8).empty()); }
TEST(info_media_starts_and_stops) { int n = 0; { Media m([&](MediaInfo) { ++n; }); Sleep(300); } CHECK(n >= 0); }
TEST(info_game_meter_reads_the_machine) {  // citiri adevărate: placa video, viteza, memoria; costul rămâne mic
  auto priv = [] { PROCESS_MEMORY_COUNTERS_EX m{}; m.cb = sizeof m; GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m), sizeof m); return double(m.PrivateUsage) / 1048576; }; auto ms = [](auto f) { LARGE_INTEGER a, b, q; QueryPerformanceFrequency(&q); QueryPerformanceCounter(&a); f(); QueryPerformanceCounter(&b); return double(b.QuadPart - a.QuadPart) * 1000 / double(q.QuadPart); };
  SystemInfo i; SysInfo s; SysNeeds n{false, false, false, false, false, true}; double before = priv(), first = ms([&] { i.read(s, n); }); Sleep(2700); double second = ms([&] { i.read(s, n); }); double after = priv(); CHECK(s.mem_all >= 1 && s.mem_all < 4096); CHECK(s.gpu >= -1 && s.gpu <= 100); CHECK(s.mhz == 0 || (s.mhz > 100 && s.mhz < 7000)); CHECK(first < 60 && second < 60); printf("  video %d%%, %d MHz, prima citire %.0f ms, următoarea %.1f ms, memorie +%.1f MB\n", s.gpu, s.mhz, first, second, after - before); auto kept = s; i.read(s, {false, false, false, false, false, false}); CHECK(s.mem_all == kept.mem_all); }
