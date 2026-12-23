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
struct FetchResult { FetchStatus status = FetchStatus::Offline; std::vector<Reading> readings; Extras extras; };
inline bool has_data(FetchStatus s) { return s == FetchStatus::Ok || s == FetchStatus::SecretRejected; }
