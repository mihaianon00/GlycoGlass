// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/alarm.h"
#include "core/fetch_types.h"
#include "core/low_help.h"
#include <optional>
#include <string>
#include <string_view>

struct Command { enum Kind { Snooze, TookCarbs, ReloadSettings, Quit, ForgetHistory, TryAlarm } kind; int force = 1; float volume = .7f; };  // force și volume: numai pentru probă, ca omul să vadă ce a ales înainte să salveze
struct Snapshot {
  std::vector<Reading> last24h; Freshness fresh = Freshness::Stale; std::optional<int> delta, predict; Extras extras;
  FetchStatus source = FetchStatus::Offline; From from = From::Nightscout; AlarmState alarm; std::optional<LowView> low; bool demo = false; ClockState clock = ClockState::Good; int64_t clock_off = 0;  // cât se adaugă la ceasul laptopului
};
inline Freshness freshness_of(const Snapshot& s, int64_t now_ms) { return s.last24h.empty() || s.clock == ClockState::Doubt ? Freshness::Stale : freshness(s.last24h.back().t_ms, now_ms); }  // singurul fel în care se judecă vechimea ultimei valori
inline constexpr size_t kMaxMessage = 256 * 1024;

std::string encode(const Snapshot&);
std::optional<Snapshot> decode_snapshot(std::string_view);
std::string encode(Command);
std::optional<Command> decode_command(std::string_view);

// Împarte fluxul în linii; o linie prea lungă e aruncată fără să strice canalul.
class LineReader {
 public:
  template <class F> void feed(std::string_view s, F&& on_line) {
    for (char c : s) {
      if (c == '\n') { if (!skip_ && !buf_.empty()) on_line(buf_); buf_.clear(); skip_ = false; }
      else if (skip_) continue;
      else if (buf_.size() >= kMaxMessage) { buf_.clear(); buf_.shrink_to_fit(); skip_ = true; }
      else buf_ += c;
    }
  }
 private:
  std::string buf_; bool skip_ = false;
};
