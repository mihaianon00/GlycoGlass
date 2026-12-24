// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/bar_view.h"
#include "core/clip_store.h"
#include "core/shelf.h"
#include "ui/panel.h"
struct NotchState { NotchTab tab = NotchTab::Now; bool pinned = false; int scroll = 0, month = 0; std::wstring message; int brightness = -1; };  // month: 0 luna aceasta
struct NotchData { const Live& live; const Settings& set; const ClipStore& clips; const Shelf& shelf; const Icons& files; };
struct NotchActions {
  std::function<void(int)> media, copy, forget, open_file, take_off, minutes, volume, brightness; std::function<void()> timer, timer_reset, awake, mute, clear_clips, clear_shelf, style, assistant, refresh, opened; std::function<void(const wchar_t*)> uri; std::function<void(size_t)> drag_file; std::function<void(RadioKey, bool)> radio;
};
inline constexpr float kNotchW = 900, kNotchH = 402;
enum class NotchShape { Hidden, Small, Full, Open };
struct NotchRules { bool on = true, covered = false, full_screen = false, alarm = false, open = false; NotchOver over = NotchOver::Small; NotchShape shape() const; };  // o alarmă are mereu întâietate
bool notch_stats(const Settings&);  // rândul cu starea calculatorului, la tema Jucători
SIZE notch_size(NotchShape, const NotchData&, const std::wstring& message);    // unități logice
void draw_notch_closed(Ui&, NotchShape, const NotchData&, const std::wstring& message);
void build_notch(Ui&, const NotchData&, NotchState&, const NotchActions&);
void big_slider(Ui&, RectF, const wchar_t* name, wchar_t glyph, int v, std::function<void(int)>); wchar_t volume_glyph(const SysInfo&);
std::vector<int> month_grid(int year, int month);  // 42 de căsuțe, de luni; 0 = gol
