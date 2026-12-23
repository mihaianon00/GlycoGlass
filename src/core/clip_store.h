// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <deque>
#include <optional>
#include <string>
#include <vector>
// Texte copiate: numai în memorie, cel mult 30. Nu se scriu nicăieri.
enum class ClipKind { Text, Link, Color };
struct ClipItem { std::wstring text; ClipKind kind; uint32_t color = 0; };
class ClipStore {
 public:
  static constexpr size_t kMax = 30, kMaxChars = 100'000;
  bool add(std::wstring text);  // false = nimic de păstrat
  void remove(size_t i); void clear(); const std::deque<ClipItem>& items() const { return v_; }
 private:
  std::deque<ClipItem> v_;
};
bool clip_private(const std::vector<std::wstring>& formats, std::optional<unsigned> history_allowed);  // managerele de parole își marchează textele
std::wstring clip_line(const std::wstring&, size_t max = 120);                                       // un singur rând, pentru listă
