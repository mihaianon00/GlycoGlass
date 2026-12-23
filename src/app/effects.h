// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/season.h"
#include "ui/layered.h"
// Ninsoarea, luminițele și Moșul. Desenele se fac o dată; un fir ușor le mută de câteva ori pe secundă, iar Windows le așază pe ecran (DirectComposition).
// Nu folosim animațiile lui: ele cer 60 de cadre pe secundă, adică o treime dintr-un nucleu în Windows (docs/masuratori.md).
struct FxPlan { FxShow show; int amount = 1; bool santa_left = false; RectI mon; float s = 1; int ground = 0; int fps = 30; int kind = 1; bool operator==(const FxPlan& o) const { return show.snow == o.show.snow && show.lights == o.show.lights && show.santa == o.show.santa && amount == o.amount && santa_left == o.santa_left && mon == o.mon && s == o.s && ground == o.ground && fps == o.fps && kind == o.kind; } };  // ground: pe ce stă Moșul, în pixeli
int flurry_count(int amount, float w_dip, float h_dip);  // câte pâlcuri de fulgi; un pâlc se mută întreg
float fall_at(float y0, float speed, float t, float h, float size);  // de sus până sub marginea de jos, apoi iar de sus
float wave_at(float t);                                  // brațul Moșului, în grade: salută puțin, apoi stă
class Effects {
 public:
  Effects(); ~Effects(); void set(const FxPlan&); void hide(bool); void stop();  // hide: nu se mai mișcă nimic; stop: nu rămâne nicio fereastră și nicio memorie
  bool running() const { return d_ != nullptr; } bool hidden() const { return hidden_; } HWND hwnd() const; void level();  // sub toate ferestrele noastre, imediat peste fundal, și când desktopul e adus în față (Win+D); click-urile trec prin ea
 private:
  struct Stage; std::unique_ptr<Stage> d_; FxPlan p_; bool hidden_ = false, failed_ = false, up_ = false;
};
