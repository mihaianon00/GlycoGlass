// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ui/canvas.h"
#include <windows.h>
#include <functional>
#include <optional>
// Fereastră transparentă desenată dintr-un Canvas. Windows păstrează imaginea; noi nu ținem nicio copie.
class Layered {
 public:
  using Proc = std::function<std::optional<LRESULT>(HWND, UINT, WPARAM, LPARAM)>;
  Layered() = default; ~Layered() { destroy(); } Layered(const Layered&) = delete;
  bool create(const wchar_t* title, DWORD ex_style, RectI px, Proc);  // px: pixeli de ecran
  void present(Canvas&, POINT at, BYTE alpha = 255);
  void shift(POINT at, BYTE alpha);  // mută și schimbă transparența fără să redeseneze
  void show(bool on); void destroy(); HWND hwnd() const { return h_; }
 private:
  static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM);
  HWND h_ = nullptr; Proc p_;
};
void pretend_screen(int w, int h, float scale);  // numai în probe: programul crede că stă pe alt monitor
float scale_at(POINT);        // 2.0 la 200%
RectI monitor_at(POINT);      // tot ecranul
RectI work_area_at(POINT);    // fără bara Windows
