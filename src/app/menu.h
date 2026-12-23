// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/bar_layout.h"
#include "ui/panel.h"
struct MenuRow { std::wstring text; std::function<void()> run; wchar_t glyph = 0; bool checked = false, line = false, danger = false; };  // line: despărțitor; run gol: titlu
void open_menu(Panel&, POINT at, const Theme&, std::vector<MenuRow>, std::function<void()> closed = nullptr, BarSide = BarSide::Bottom);  // se deschide deasupra sau dedesubt, unde e loc; lângă o bară de pe altă margine, spre mijlocul ecranului
SIZE menu_size(const std::vector<MenuRow>&, const Theme&);             // unități logice
void build_menu(Ui&, const std::vector<MenuRow>&, std::function<void(size_t)> pick);
