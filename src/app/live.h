// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/apps.h"
#include "app/notices.h"
#include "app/switches.h"
#include "core/day_state.h"
#include "core/focus_timer.h"
#include "core/protocol.h"
#include <memory>
#include <string>
// Tot ce se schimbă singur și apare în bară sau în notch.
struct SysInfo { int battery = -1, cpu = -1, mem = -1, volume = -1; bool charging = false, muted = false, wifi = false, online = false; int64_t disk_gb = -1, disk_all = -1; std::wstring net; int gpu = -1, mhz = 0; float mem_gb = 0, mem_all = 0; bool operator==(const SysInfo&) const = default; };
struct MediaInfo { bool any = false, playing = false; std::wstring title, artist; Picture cover; uint64_t stamp = 0; int64_t at_ms = 0, long_ms = 0, seen_ms = 0; };  // at_ms din long_ms, la ora seen_ms; 0 = programul nu spune  // stamp: se schimbă odată cu piesa
struct Live { const Snapshot* snap = nullptr; bool guard_lost = false, hidden = false, assistant_ok = false, awake = false; int64_t now = 0; SysInfo sys; MediaInfo media; FocusTimer timer; RadioStates radio; std::shared_ptr<const Notices> notices; int desk = -1; bool desk_open = false; DayState day; PlayClock play; int momo = 0; };  // desk: câte iconițe are omul pe birou; desk_open: extensia HUD-ului e deschisă
  // notices gol: oprite din setări sau Windows nu dă voie
struct CpuMeter { uint64_t idle = 0, all = 0; int step(uint64_t idle_now, uint64_t all_now) { uint64_t di = idle_now - idle, da = all_now - all; bool first = all == 0; idle = idle_now; all = all_now; return first || da == 0 || di > da ? -1 : int(100 - di * 100 / da); } };  // procente, de la măsurarea trecută
