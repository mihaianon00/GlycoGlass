// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/menu.h"
#include "core/settings.h"
#include <functional>
#include <string>
#include <vector>
// Meniurile din clic dreapta, desenate de noi: pe un widget, pe iconița de lângă ceas și pe locul gol al biroului.
struct MenuActions { std::function<void()> link, unwell, picture, theme, edit, files, screen, windows_menu, to_windows, leave, discreet, on_top, lock, open, alarms, stop, guide; };
std::vector<MenuRow> widget_menu(const Widget&, const MenuActions&); std::vector<MenuRow> desk_menu(const MenuActions&); std::vector<MenuRow> tray_rows(const MenuActions&);
// O fereastră fără desen, sub toate ale noastre și deasupra fundalului: prinde clicul dreapta de pe birou. Merge numai cât iconițele Windows sunt ascunse, altfel le-ar sta în cale. Nu ascultăm mouse-ul din alte ferestre.
class DeskFloor {
 public:
  struct Events { std::function<void(POINT)> menu; std::function<void(std::vector<std::wstring>)> drop; };
  explicit DeskFloor(Events e) : ev_(std::move(e)) {} ~DeskFloor() { set(false); } DeskFloor(const DeskFloor&) = delete;
  void set(bool on); void level(); HWND hwnd() const { return h_; }
  static bool bare();                 // nu se vede nicio iconiță Windows pe birou
  void windows_menu(POINT);           // meniul Windows, pentru cine îl vrea pe acela
 private:
  static LRESULT CALLBACK proc(HWND, UINT, WPARAM, LPARAM); Events ev_; HWND h_ = nullptr; bool up_ = false; RectI at_{};
};
