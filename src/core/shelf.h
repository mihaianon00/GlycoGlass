// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <filesystem>
#include <string>
#include <vector>
// Raftul ține numai locul fișierelor, nu le copiază și nu le mută.
class Shelf {
 public:
  static constexpr size_t kMax = 24;
  explicit Shelf(std::filesystem::path file) : file_(std::move(file)) {} void load(); bool add(const std::vector<std::wstring>&); void remove(size_t); void clear(); const std::vector<std::wstring>& items() const { return v_; }
 private:
  void save() const; std::filesystem::path file_; std::vector<std::wstring> v_;
};
