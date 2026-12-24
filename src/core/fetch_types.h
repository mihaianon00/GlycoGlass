// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/reading.h"
#include <optional>
#include <vector>

enum class FetchStatus { Ok, Denied, Offline, BadResponse, SecretRejected };  // SecretRejected: site-ul merge public, cheia e greșită
struct Extras {
  std::optional<double> iob_u, cob_g, basal_uh, reservoir_u, last_dose_u, carbs_g, carbs_4h;
  std::optional<int64_t> sensor_ms, cannula_ms, insulin_ms, last_dose_ms, carbs_ms;
  bool operator==(const Extras&) const = default;
};
struct FetchResult { FetchStatus status = FetchStatus::Offline; std::vector<Reading> readings; Extras extras; int64_t server_ms = 0; uint64_t server_tick = 0; };  // server_ms: ora scrisă de server în răspuns, 0 = nu a spus-o; server_tick: cronometrul din clipa aceea
enum class ClockState { Good, Fixed, Doubt };  // Fixed: ceasul laptopului e greșit, vârstele sunt corectate; Doubt: valori din viitor și serverul nu spune ora, deci nu știm cât de vechi sunt
inline constexpr int64_t kFuture = 2 * kMinute;  // cu cât poate fi o valoare „înaintea” noastră fără să fie greșită
inline bool has_data(FetchStatus s) { return s == FetchStatus::Ok || s == FetchStatus::SecretRejected; }
