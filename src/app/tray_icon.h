// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/protocol.h"
#include "core/settings.h"
#include <windows.h>
#include <string>
// Iconița de lângă ceas, cât laptopul arată ca Windows: glicemia dintr-o privire și semnul că alarmele merg.
struct TrayText { std::wstring value, tip; uint32_t color = 0; bool operator==(const TrayText&) const = default; };
TrayText tray_text(const Snapshot&, const Settings&, bool guard_lost, int64_t now_ms);
std::vector<uint32_t> draw_tray(const TrayText&, int px);  // BGRA
class TrayIcon {
 public:
  ~TrayIcon() { hide(); }
  void show(HWND owner, UINT message, const TrayText&, const wchar_t* balloon = nullptr); void hide(); void taskbar_again() { on_ = false; was_ = {}; }  // Explorer a repornit: o punem din nou
  bool on() const { return on_; }
 private:
  HWND h_ = nullptr; HICON icon_ = nullptr; bool on_ = false; TrayText was_;
};
