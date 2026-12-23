// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/menu.h"
#include "app/pieces.h"
#include "ui/layered.h"
// Pastila din modul Windows: glicemia rămâne la vedere, iar o apăsare aduce GlycoGlass înapoi.
struct PillEvents { std::function<void()> back, themes, quit; std::function<void(POINT)> moved; };
inline constexpr float kPillW = 200, kPillH = 40;
void draw_pill(Canvas&, const Glance&, const Theme&, bool hot);
class Pill {
 public:
  explicit Pill(PillEvents e) : ev_(std::move(e)) {} ~Pill() { close(); }
  void set(const Settings&, bool on); void live(const Snapshot&, bool lost, int64_t now); void around(bool full_screen); void close(); bool is_open() const { return w_.hwnd() != nullptr; }
 private:
  void draw(); std::optional<LRESULT> msg(HWND, UINT, WPARAM, LPARAM); PillEvents ev_; Layered w_; Panel menu_; Settings set_; Snapshot snap_; bool lost_ = false, hot_ = false, down_ = false, moved_ = false, full_ = false; int64_t now_ = 0; RectI rc_; POINT from_{}, at0_{}; float s_ = 1; std::wstring sig_;
};
