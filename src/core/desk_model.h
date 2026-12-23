// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
// Iconițele de pe birou, fără ferestre: ce sunt, în ce ordine stau și unde.
enum class DeskGroup { System, Folder, App, Doc, Picture, Other };
struct DeskItem { std::wstring name, target; DeskGroup group = DeskGroup::Other; int x = 0, y = 0; bool operator==(const DeskItem&) const = default; };  // target: drumul întreg sau „::{…}” pentru cele ale Windows; x, y: locul lor pe biroul Windows
inline constexpr wchar_t kBinItem[] = L"::{645FF040-5081-101B-9F08-00AA002F954E}", kPcItem[] = L"::{20D04FE0-3AEA-1069-A2D8-08002B30309D}";
DeskGroup desk_group(const std::wstring& target, bool folder);
std::string pack_desk(const std::vector<DeskItem>&); std::vector<DeskItem> unpack_desk(const std::string&);  // rânduri; un rând stricat se sare
void order_desk(std::vector<DeskItem>&, DeskOrder);
DeskPlace desk_place(const DeskSettings&, const Theme&);  // „din temă” devine locul temei
struct DeskCell { RectF r; int block = 0; bool operator==(const DeskCell&) const = default; };  // block: fiecare grup alăturat are fereastra lui
std::vector<DeskCell> desk_cells(RectF area, const std::vector<RectF>& busy, float cw, float ch, DeskPlace);  // toate locurile libere, în ordinea în care se umplu
void split_sides(std::vector<DeskCell>&, int items);  // jumătate în dreapta, jumătate în stânga
std::vector<DeskCell> wing_cells(const std::vector<DeskCell>& sides, int items, float mid);  // aripile HUD-ului: două grupuri egale și strânse, citite pe rânduri, în jurul înălțimii mid; stânga prima
struct DeskPage { int first = 0, count = 0, left = 0; }; DeskPage desk_page(int items, int cells, int page); int desk_pages(int items, int cells);  // dacă nu încap toate, ultimul loc duce la pagina următoare; left: câte mai sunt
std::vector<DeskItem> moved_items(const std::vector<DeskItem>& before, const std::vector<DeskItem>& now);  // cele care nu mai sunt unde le-a lăsat omul, cu locul lor vechi
