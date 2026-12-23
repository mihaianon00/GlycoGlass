// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/notch_view.h"
#include "core/runtime.h"
// Fereastra de sus. Închisă arată puțin; deschisă arată taburile.
class Notch {
 public:
  Notch(const RunOptions&, NotchActions outside);  // comenzile pentru listă și raft le face singur
  ~Notch(); Notch(const Notch&) = delete;
  void set(const Settings&); void live(const Live&); void around(bool covered, bool full_screen, bool alarm); void open(NotchTab); void toggle(NotchTab); void close();  // toggle: a doua apăsare pe același buton închide
  void message(const std::wstring&); void display_changed(); void brightness(int);
  bool is_open() const { return rules_.open; } bool shown() const { return p_.is_open(); } RectI rect() const; HWND hwnd() const { return p_.hwnd(); } ClipStore& clips() { return clips_; }
 private:
  std::optional<LRESULT> msg(UINT, WPARAM, LPARAM); void decide(); void frame(); void hover(bool); NotchData data() const { return {live_, set_, clips_, shelf_, files_}; } RectI place(SIZE) const; void build(Ui&); void clipboard(); void icons(); std::vector<uint32_t> picture(NotchShape); void copy(int);
  RunOptions opt_; NotchActions a_; Settings set_; Live live_; Snapshot none_; ClipStore clips_; Shelf shelf_; Icons files_; NotchState st_; NotchRules rules_; NotchShape shape_ = NotchShape::Hidden; Layered sink_; Panel p_; std::wstring sig_, msg_; std::string dressed_; int step_ = 0, tries_ = 0; SIZE from_{}, to_{}; std::vector<uint32_t> pic_; SIZE pic_size_{}; bool inside_ = false, listening_ = false, moving_ = false, opening_ = false;
};
std::optional<std::wstring> read_clipboard(HWND owner, bool& busy);  // gol pentru parole și pentru orice nu e text
bool write_clipboard(HWND owner, const std::wstring&);
