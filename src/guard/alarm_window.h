// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "guard/alarm_text.h"
#include "ui/layered.h"
#include <functional>
// Cardul de sus, marginea ecranului și, la cele grave, tot ecranul. Nu folosește temele: arată la fel mereu.
RectF alarm_size(const CardText&);                                   // unități logice
std::vector<RectF> alarm_buttons(const CardText&);
void draw_alarm(Canvas&, const CardText&, const Snapshot&, const Settings&);
RectF full_size(const CardText&); std::vector<RectF> full_buttons(const CardText&);  // panoul din mijloc, când alarma ia tot ecranul
void draw_full(Canvas&, const CardText&, const Snapshot&, const Settings&, bool hotkey);
void draw_edge(Canvas&, int side, int depth, float solid, uint32_t);  // 0 sus, 1 jos, 2 stânga, 3 dreapta
uint32_t alarm_color(const CardText&, const Snapshot&), edge_color(const CardText&, const Snapshot&);  // roșu: mică; portocaliu: mare sau se schimbă repede; galben: numai atenție; gri: fără date
// Umbra care acoperă ecranul: o singură culoare, fără imagine în memorie. Nu lasă apăsările să treacă dincolo de ea.
class Shade { public: ~Shade() { hide(); } void show(RectI, uint32_t rgb, BYTE alpha); void tint(uint32_t rgb); void hide(); HWND hwnd() const { return h_; } private: HWND h_ = nullptr; uint32_t rgb_ = 0; };
class AlarmWindow {
 public:
  explicit AlarmWindow(std::function<void(Command)> f) : on_(std::move(f)) {}
  void show(const Snapshot&, const Settings&, SoundResult, int64_t now_ms);
  void hide(); void pulse(); bool full() const { return full_.hwnd() != nullptr; }  // chemată de două ori pe secundă cât e vizibilă marginea
  bool edge_visible() const { return edge_[0].hwnd() != nullptr; }
 private:
  void edges(int kind, uint32_t color); std::optional<LRESULT> msg(HWND, UINT, WPARAM, LPARAM); void take_screen(const CardText&, const Snapshot&, const Settings&);
  std::function<void(Command)> on_; Layered card_, full_, edge_[4]; Shade shade_; CardText cur_; int64_t last_t_ = 0; float s_ = 1, fs_ = 1; RectI mon_; uint32_t edge_color_ = 0; int edge_kind_ = 0; bool dim_ = false, strong_ = false, key_ = false;
};
