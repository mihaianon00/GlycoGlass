// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/theme.h"
#include "ui/layered.h"
// Clopoțelul de Crăciun: atârnă în dreapta sus. Apăsat, pornește colindul și se leagănă; apăsat iar, tace. Tras cu mouse-ul, se mută de-a lungul marginii de sus.
inline constexpr float kBellW = 200, kBellH = 246, kBellSmall = .62f, kBellSide = 194;  // kBellSide: cât e de la mijlocul lui până la marginea din dreapta, ca să stea deasupra panoului
struct BellLook { bool playing = false, hot = false, label = true; float time = 0, swing = 0; };  // time: secunde; swing: 0 stă, 1 se leagănă de-a binelea
enum class BellPart { All, Base, Ribbon, Tongue, Body, Bow, Note }; void draw_bell(Canvas&, const Theme&, const BellLook&, BellPart = BellPart::All);  // bucățile se desenează o dată, apoi placa video le leagănă; Base: scrisul și locul nevăzut care simte apăsarea
// Când se vede. Cât cântă (și câteva secunde după), stă peste ferestre, ca să poată fi oprit: acolo e mai mic și fără scris. Când tace, stă pe birou, sub ferestre, ca panourile.
struct BellRules { bool on = false, playing = false, covered = false, blocked = false, fresh = false; bool visible() const { return !blocked && (playing || on || fresh); } bool above() const { return playing || (fresh && covered); } bool tiny() const { return above() && covered; } };  // fresh: abia oprit
struct BellEvents { std::function<void()> toggle; std::function<void(POINT)> menu; std::function<void(float)> moved; };  // moved: unde e mijlocul lui, ca parte din lățimea ecranului
class CarolBell {
 public:
  explicit CarolBell(BellEvents); ~CarolBell(); CarolBell(const CarolBell&) = delete;
  void set(bool on, bool playing, float at, const Theme&, bool still, HWND below);  // at: -1 = locul lui obișnuit; still: omul nu vrea animații; below: bara de sus stă peste panglică
  void around(bool covered, bool blocked); void close(); RectI rect() const { return full_; } bool shown() const { return seen_; } HWND hwnd() const { return w_.hwnd(); } const BellRules& rules() const { return rules_; } bool swinging() const { return st_ != nullptr; }

 private:
  struct Stage; void decide(); void draw(); void place(); void level(); void swing(bool on); std::optional<LRESULT> msg(HWND, UINT, WPARAM, LPARAM);
  BellEvents ev_; Layered w_; BellRules rules_; BellLook look_; Theme t_; RectI full_, rc_; HWND below_ = nullptr; float s_ = 1, at_ = -1; bool seen_ = false, small_ = false, still_ = false, down_ = false, moved_ = false; POINT from_{}; int x0_ = 0; std::unique_ptr<Stage> st_;
};
