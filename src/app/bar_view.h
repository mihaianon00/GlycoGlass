// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/bar_layout.h"
#include "app/live.h"
#include "app/pieces.h"
#include <map>
enum class CellKind { Start, App, Assistant, Control, Hud, Tray, More };
struct Cell { CellKind kind; int app = -1; bool operator==(const Cell&) const = default; };
struct BarPlan { std::vector<BarItem> left, right; std::vector<Cell> cells; BarIn in; std::vector<int> more; };  // more: programele fixate care nu au încăput; ies la mouse, din butonul „+N”
using Icons = std::map<std::wstring, Picture>;  // cheia: icon_key
std::wstring icon_key(const BarApp&);
const wchar_t* item_name(BarItem);
bool item_visible(BarItem, const Live&, const Settings&);  // fără date, piesa nu ocupă loc; glicemia apare mereu
BarPlan plan_bar(const Settings&, const std::vector<BarApp>&, const Live&, float screen_w);
std::vector<BarItem> all_figures(const BarPlan&, const Live&, const Settings&);  // ce iese la mouse: toate cifrele de diabet, apoi ce nu a încăput
void draw_figure_cards(Canvas&, const std::vector<BarItem>&, const std::vector<RectF>&, const Live&, const Settings&, const Theme&, int hot); struct BarLook; void draw_app_cards(Canvas&, const std::vector<int>&, const std::vector<RectF>&, const std::vector<BarApp>&, const Icons&, const Live&, const Settings&, const Theme&, int hot);
std::vector<RectF> card_grid(int n, int per_row, float w, float h, float pad, float gap); std::wstring figure_text(BarItem, const Live&, const Settings&);
bool item_fits(const BarPlan&, BarItem);  // false = e în plan, dar nu a încăput
std::wstring bar_signature(const BarPlan&, const std::vector<BarApp>&, const Live&, const Settings&);  // ce se vede; se schimbă = redesenăm
struct BarLook { int hover = -1, press = -1, item = -1; float label = 0; int drag = -1; float drag_x = 0; };
void draw_bar(Canvas&, Pt origin, const BarPlan&, const BarOut&, const std::vector<BarApp>&, const Icons&, const Live&, const Settings&, const Theme&, const BarLook&);
std::wstring date_short(int64_t ms); std::wstring date_long(int64_t ms); std::wstring clock_hm(int64_t ms); std::wstring countdown(int64_t ms);
SYSTEMTIME local_time(int64_t ms);
std::wstring cell_label(const BarPlan&, int cell, const std::vector<BarApp>&, const Live&, const Settings&); float tip_width(Canvas&, const std::wstring&); void draw_tip(Canvas&, RectF, const std::wstring&, const Theme&, float alpha);  // numele de sub mouse; la barele în picioare are fereastra lui
