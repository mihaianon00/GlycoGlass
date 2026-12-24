// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/apps.h"
#include "ui/layered.h"
// Află de la Windows când se deschid, se mută sau se închid ferestre. Fără verificări la secundă.
bool is_full_screen(LONG_PTR style, RectI frame, RectI monitor);  // film, joc, prezentare; o fereastră doar mărită nu se pune
void stay_low(HWND, bool& up);  // sub toate ferestrele; cât biroul e adus în față (Win+D), chiar deasupra lui
bool under_desktop(HWND);  // „Arată desktopul” a pus biroul Windows peste fereastra asta
bool hides_all(RectI window, RectI area);  // cu mică toleranță la margini
class DesktopWatch {
 public:
  explicit DesktopWatch(std::function<void()> changed, std::function<void()> tray_shown, std::function<void()> moved = nullptr); ~DesktopWatch(); void refresh(); void moved(); void hook_tray();  // tray_shown: bara Windows a reapărut
  const std::vector<AppWindow>& windows() const { return v_; } HWND front() const { return front_; } bool full_screen() const { return full_; } bool covered(RectI) const; bool filled(RectI) const;  // filled: o fereastră mărită acoperă tot desktopul
 
 private:
  static void CALLBACK event(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD); std::optional<LRESULT> msg(UINT, WPARAM);
  std::function<void()> f_, tray_, moved_; void look(); Layered w_; std::vector<AppWindow> v_; std::vector<std::pair<HWND, RectI>> at_; HWND front_ = nullptr; bool full_ = false; UINT shell_ = 0, made_ = 0; std::vector<HWINEVENTHOOK> hooks_; HWINEVENTHOOK tray_hook_ = nullptr; static DesktopWatch* self_;
};
