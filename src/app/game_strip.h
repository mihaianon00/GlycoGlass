// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/pieces.h"
#include "ui/layered.h"
// Banda mică din timpul jocului: glicemia, cât ai jucat, placa video. Mouse-ul trece prin ea și nu punem nimic în joc.
inline constexpr float kStripH = 34; float strip_width(Canvas&, const Glance&, const Live&, const std::wstring& say, bool stats = false), strip_height(const Live&, bool stats); void draw_strip(Canvas&, const Glance&, const Live&, const Theme&, const std::wstring& say, bool stats = false);
class GameStrip {
 public:
  ~GameStrip() { w_.destroy(); } void set(const Settings& s) { set_ = s; sig_.clear(); } void show(bool on, const Live&, bool lost); void say(const std::wstring& t, int64_t until) { say_ = t; until_ = until; sig_.clear(); } bool is_open() const { return w_.hwnd() != nullptr; }
 private:
  Layered w_; Settings set_; std::wstring sig_, say_; int64_t until_ = 0;
};
