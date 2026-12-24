// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <cstdlib>
// Ora adevărată. Vechimea unei valori se judecă după ora serverului Nightscout, dusă mai departe de cronometrul laptopului
// (care merge și în somn), nu după ceasul din Windows: un ceas rămas în urmă ar arăta o valoare veche drept nouă.
class TrueClock {
 public:
  static constexpr int64_t kNear = 120'000, kBack = 90'000;
  void heard(int64_t server_ms, uint64_t tick) { server_ = server_ms; at_ = tick; }
  bool known() const { return server_ > 0; }
  int64_t offset(int64_t laptop_ms, uint64_t tick) {  // cât se adaugă la ora laptopului; 0 cât timp sunt apropiate
    if (!known()) return off_; int64_t d = server_ + int64_t(tick - at_) - laptop_ms;
    if (std::llabs(d) <= (off_ ? kBack : kNear)) off_ = 0; else if (!off_ || std::llabs(d - off_) > 5'000) off_ = d;
    return off_;
  }
 private:
  int64_t server_ = 0, off_ = 0; uint64_t at_ = 0;
};
