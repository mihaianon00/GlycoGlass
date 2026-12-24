// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/fetch_types.h"
#include <functional>
// Nightscout și telefonul, amândouă pornite: rămâne drumul cu valoarea mai nouă. Dacă internetul cade, telefonul merge primul cinci minute,
// ca o cerere care nu răspunde să nu întârzie glicemia.
class TwoWays {
 public:
  using Ask = std::function<FetchResult()>;
  FetchResult read(bool phone_first, uint64_t tick, const std::function<int64_t()>& now, const Ask& site, const Ask& phone) {
    const bool ph = phone_first || tick < rest_; auto r = ph ? phone() : site(); if (!good(r, now())) { auto q = ph ? site() : phone(); if (newer(q, r)) r = std::move(q); }
    r.mixed = true; if (r.from == From::Phone && !ph) rest_ = tick + 5 * 60'000; else if (r.from == From::Nightscout) rest_ = 0; return r;
  }
  void site_extras(const Extras& e) { dated_ = e; }
  Extras merged(const Extras& phone) const { auto e = dated_; e.iob_u = phone.iob_u; e.cob_g = phone.cob_g; e.basal_uh = {}; e.reservoir_u = {}; return e; }  // telefonul nu știe vârsta senzorului sau ultima doză: rămân cele cu dată, de la Nightscout
 private:
  static bool good(const FetchResult& r, int64_t now) { return has_data(r.status) && !r.readings.empty() && now - r.readings.back().t_ms < 10 * kMinute; }
  static bool newer(const FetchResult& a, const FetchResult& b) { if (has_data(a.status) != has_data(b.status)) return has_data(a.status); return !a.readings.empty() && (b.readings.empty() || a.readings.back().t_ms > b.readings.back().t_ms); }
  uint64_t rest_ = 0; Extras dated_;
};
