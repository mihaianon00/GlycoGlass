// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <filesystem>
#include <string>
#include <vector>
// Programele folosite ultima dată, cele mai noi primele. Rămân numai pe acest laptop.
struct Used { std::wstring name, target; bool operator==(const Used&) const = default; };
class Recent {
 public:
  static constexpr size_t kMax = 14; explicit Recent(std::filesystem::path file) : file_(std::move(file)) {}
  void load(); bool touch(const Used&);  // adevărat dacă s-a schimbat ordinea
  void save(); void clear(); const std::vector<Used>& items() const { return v_; }  // save scrie numai dacă e ceva nou
 private:
  std::filesystem::path file_; std::vector<Used> v_; bool dirty_ = false;
};
