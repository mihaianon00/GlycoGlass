// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/hud_view.h"
#include "ui/layered.h"
#include <memory>
// Ce se mișcă la HUD, în ferestrele lui: cununa din jurul glicemiei (o rotește Windows) și butonul de sub mouse. Fereastra cu cifrele nu se redesenează niciodată pentru mișcare.
class HudParts {
 public:
  HudParts(); ~HudParts();
  void place(HWND main, Pt mid_px, float k, const Theme&);  // k: pixeli pentru o unitate din plasă
  bool ok() const { return st_ != nullptr; }                 // fals: Windows nu poate, cununa se desenează odată cu cifrele
  void level(HWND main); void show(bool); void hover(HWND main, Pt at_px, float k, size_t slot, const HudItem*, const Theme&); bool hovering() const { return on_; } void tick(float seconds);
 private:
  void paint(); struct Stage; std::unique_ptr<Stage> st_; Layered hot_; HudItem item_; Theme t_; Pt at_{}; float k_ = 1, turn_ = 0; size_t slot_ = 0; bool on_ = false, failed_ = false;
};
// Umbra peste tot ecranul când HUD-ul e adus în față; un click sau o tastă o închide.
class Veil { public: ~Veil() { close(); } void open(RectI, uint32_t rgba, std::function<void()> shut, std::function<void(int)> digit); void close(); bool is_open() const { return h_ != nullptr; } private: static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM); HWND h_ = nullptr; HBRUSH b_ = nullptr; std::function<void()> shut_; std::function<void(int)> digit_; };
