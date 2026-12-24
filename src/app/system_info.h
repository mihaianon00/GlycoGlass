// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/live.h"
#include <memory>
#include <optional>
// Se citește numai cât bara sau notch-ul se văd.
struct SysNeeds { bool battery = true, cpu = false, disk = false, volume = false, net = false, game = false; };
class SystemInfo {
 public:
  SystemInfo(); ~SystemInfo(); void read(SysInfo&, const SysNeeds&); bool set_volume(int pct); bool set_muted(bool);
 private:
  struct Com; std::unique_ptr<Com> c_; CpuMeter cpu_; int64_t net_at_ = 0, disk_at_ = 0;
};
struct PowerFacts { unsigned char flag = 128, percent = 255; bool present = false, ups = false; };
int battery_shown(const PowerFacts&);  // -1: nu e laptop. Un calculator de birou cu UPS spune și el că are baterie, dar aceea nu se arată
bool has_battery(); void pretend_battery(std::optional<bool>);  // pretend: pentru probe
std::optional<int> read_brightness(); bool set_brightness(int pct);  // ecranul laptopului; încet, se cheamă de pe alt fir
