// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/reading.h"
#include <filesystem>
#include <span>
// Un fișier pe lună (UTC), 90 de zile, fără duplicate. În memorie stau doar ultimele 26 de ore.
class History {
 public:
  explicit History(std::filesystem::path dir);
  void add(std::span<const Reading>); void clear();  // clear: șterge și fișierele
  std::vector<Reading> since(int64_t ms) const;
  const std::vector<Reading>& recent() const { return mem_; }

 private:
  std::vector<Reading> read_file(const std::filesystem::path&) const;
  void trim();
  std::filesystem::path dir_;
  std::vector<Reading> mem_;
};
