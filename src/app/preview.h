// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/apps.h"
#include "app/bar_layout.h"
#include "core/geometry.h"
#include "core/settings.h"
#include <functional>
// Miniaturile vii ale ferestrelor, desenate de Windows. Noi nu fotografiem ecranul.
struct PreviewCard { RectF card, thumb, close; };
std::vector<PreviewCard> preview_layout(const std::vector<SIZE>& sources, float max_w);  // unități logice
struct PreviewEvents { std::function<void(HWND)> pick, close; std::function<void(bool)> hover; };
class Preview {
 public:
  explicit Preview(PreviewEvents e) : ev_(std::move(e)) {} ~Preview() { close(); }
  void open(const std::vector<HWND>&, const std::wstring& app, POINT top, const Theme&, BarSide = BarSide::Bottom); void open_all(const std::vector<HWND>&, const Theme&); void next(); HWND chosen() const { return hot_ >= 0 && size_t(hot_) < src_.size() ? src_[size_t(hot_)] : nullptr; } void close();  // open_all: toate ferestrele, la mijlocul ecranului; next: următoarea aleasă
  bool is_open() const { return h_ != nullptr; } bool under_mouse() const;
 private:
  static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM); void draw(); int hit(LPARAM, bool& x) const;
  PreviewEvents ev_; HWND h_ = nullptr; std::vector<HWND> src_; std::vector<HANDLE> live_; std::vector<PreviewCard> cards_; std::vector<uint32_t> px_; Theme t_; std::wstring app_; int w_ = 0, hh_ = 0, hot_ = -1; bool hot_x_ = false, in_ = false, all_ = false; float s_ = 1;
};
