// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "guard/alarm_text.h"
#include "ui/layered.h"
#include <functional>
// Cardul de sus și marginea ecranului. Nu folosește temele: arată la fel mereu.
RectF alarm_size(const CardText&);                                   // unități logice
std::vector<RectF> alarm_buttons(const CardText&);
void draw_alarm(Canvas&, const CardText&, const Snapshot&, const Settings&);
class AlarmWindow {
 public:
  explicit AlarmWindow(std::function<void(Command)> f) : on_(std::move(f)) {}
  void show(const Snapshot&, const Settings&, SoundResult, int64_t now_ms);
  void hide(); void pulse();  // chemată de două ori pe secundă cât e vizibilă marginea
  bool edge_visible() const { return edge_[0].hwnd() != nullptr; }
 private:
  void edges(bool on, uint32_t color); std::optional<LRESULT> msg(HWND, UINT, WPARAM, LPARAM);
  std::function<void(Command)> on_; Layered card_, edge_[4]; CardText cur_; int64_t last_t_ = 0; float s_ = 1; RectI mon_; uint32_t edge_color_ = 0; bool dim_ = false, strong_ = false;
};
