// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Wi-Fi și Bluetooth, comutate direct. Încet (zeci de ms): se cheamă numai de pe alt fir.
enum class RadioKey { Wifi, Bluetooth };
struct RadioStates { int wifi = -1, bluetooth = -1; int of(RadioKey k) const { return k == RadioKey::Wifi ? wifi : bluetooth; } bool operator==(const RadioStates&) const = default; };  // -1 nu există sau nu știm, 0 oprit, 1 pornit
RadioStates read_radios(); bool set_radio(RadioKey, bool on);
