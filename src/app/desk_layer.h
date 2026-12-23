// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/desk_shell.h"
#include "app/icon_store.h"
#include "app/menu.h"
#include "core/desk_model.h"
#include "core/runtime.h"
#include "core/taskbar.h"
#include "ui/layered.h"
#include <atomic>
#include <map>
#include <memory>
// Iconițele de pe birou, desenate de noi în jurul HUD-ului, în locul și ordinea temei. Cele din Windows sunt doar ascunse.
struct DeskEvents { std::function<void(const DeskItem&)> open, reveal, pin; std::function<void()> themes, windows, settings, all; };
std::vector<std::wstring> name_lines(Canvas&, const std::wstring&, float w, const TextStyle&);  // cel mult două rânduri; ce nu încape se scurtează
void draw_desk_cell(Canvas&, RectF, const std::wstring& name, const Picture&, const Theme&, float icon, bool names, bool hot, bool picked);
std::vector<DeskItem> demo_desk(const Settings&);  // iconițe inventate, plus programele din bară
SIZE desk_cell(const DeskSettings&);  // unități logice
class DeskLayer {
 public:
  DeskLayer(const RunOptions&, DeskEvents); ~DeskLayer() { close(); } DeskLayer(const DeskLayer&) = delete;
  void set(const Settings&, RectF area, std::vector<RectF> busy);  // unități logice; busy: locurile ocupate de widgeturi
  void expand(bool open, bool lifted); bool open() const { return ext_; } int count() const { return have_ ? int(all_.size()) : -1; }  // extensia HUD-ului: aripi de sticlă cu ce e pe birou; lifted: și peste ferestre
  void tick(); void level(); void refresh(); void recolor(); void close();          // tick: a apărut sau a dispărut ceva de pe birou?
  int shown() const { return page_info_.count; } int total() const { return int(items_.size()); }
 private:
  static constexpr UINT kItems = WM_APP + 1, kTurn = WM_APP + 2; static constexpr UINT_PTR kPics = 1, kFade = 2; struct Slot { RectF r; int item; }; struct Block { Layered w; RectI rc; std::vector<Slot> v; std::vector<uint32_t> glass; int hot = -1; bool in = false; };  // item -1: „mai multe”
  void arrived(DeskRead); void layout(bool force = false); void draw(Block&); void load(); bool take(); Picture dress(const DeskItem&, const Picture&) const; void windows_icons(); void put_back(); std::optional<LRESULT> msg(int id, HWND, UINT, WPARAM, LPARAM); int at(const Block&, LPARAM) const; void menu(int item, POINT); void turn(int by); void dropped(int item, std::vector<std::wstring>); uint64_t stamp() const; std::string own_for(const DeskItem&) const; bool may() const { return opt_.demo.empty() || opt_.taskbar; }
  RunOptions opt_; DeskEvents ev_; IconStore store_; WindowsIcons icons_; Settings set_; RectF area_; std::vector<RectF> busy_; std::vector<DeskItem> all_, items_; std::map<int, std::unique_ptr<Block>> blocks_; std::map<std::wstring, Picture> pics_; std::map<std::wstring, bool> asked_; std::vector<HANDLE> helpers_; Layered sink_; Panel menu_; std::atomic<bool> reading_ = false; bool ext_ = false, lift_ = false, plate_ = false; int fade_ = 255; bool have_ = false, again_ = false, closed_ = false, raised_ = false, down_ = false, open_ = false, dragging_ = false; int page_ = 0, px_ = 0, cells_ = 0; DeskPage page_info_; int icon_ = 46; std::wstring sig_, picked_; std::string dressed_; float s_ = 1; POINT from_{}; int press_ = -2; uint64_t stamp_ = 0;
};
