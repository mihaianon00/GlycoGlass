// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/hud_parts.h"
#include "app/pieces.h"
#include "core/edit_ops.h"
#include "ui/layered.h"
struct WidgetEvents {
  std::function<void(size_t, POINT)> menu; std::function<void(size_t)> open; std::function<void(size_t, int)> select; std::function<void()> begin_drag, end_drag;
  std::function<void(size_t, RectI)> set_rect; std::function<bool(size_t, int, RectF)> set_piece; std::function<void(size_t, int)> remove; std::function<void(size_t, RectI)> moved; std::function<void(size_t, int, RectF)> tap; std::function<void(int)> hud;  // hud: un buton al HUD-ului, mijlocul lui (kHudCore) sau închiderea; tap: click pe o piesă, fără editare; x, y: unde în ea, w, h: cât e ea; moved: tras direct, fără editare
};
class WidgetWindow {
 public:
  WidgetWindow(size_t index, WidgetEvents* ev) : i_(index), ev_(ev) {}
  void set(const Widget&, const Settings&, bool editing, bool selected, int piece);  // recreează doar ce s-a schimbat
  void update(const Snapshot&, bool guard_lost, int64_t now_ms);                     // redesenează numai dacă s-a schimbat ceva vizibil
  void background_changed() { glass_.clear(); draw(); }
  bool wants(PieceKind k) const { return find_piece(wd_, k) >= 0; } void state(const Live&);  // numai pentru piesele care arată starea laptopului; Live trăiește cât programul
  void lift(bool on); bool lifted() const { return lift_; } RectI core() const;  // lift: HUD-ul adus peste ferestre; core: glicemia din mijlocul lui, în pixeli
  void song(bool playing, int part);  // numai dacă are cutia muzicală
  bool raised() const { return raised_; } void place();  // la nivelul desktopului sau deasupra
  bool alive() const { return IsWindow(w_.hwnd()); } HWND hwnd() const { return w_.hwnd(); }
 private:
  void draw(); void drop(); std::wstring signature() const; std::optional<LRESULT> msg(HWND, UINT, WPARAM, LPARAM); RectI px() const; float tilt() const; int pad() const { return editing_ ? cap_ ? 28 : 18 : 0; } int top() const { return pad() + (editing_ || !cap_ ? 0 : 28); }
  struct Hit { enum K { None, Handle, Remove, Corner, PieceBody, Body } k = None; int i = -1; }; Hit hit(float x, float y) const; RectF piece_rect(int) const;
  size_t i_; WidgetEvents* ev_; Layered w_; Widget wd_; Settings set_; Snapshot snap_; bool lost_ = false, editing_ = false, selected_ = false, hover_ = false, dragging_ = false, moving_ = false, raised_ = false; const Live* live_ = nullptr; std::unique_ptr<HudParts> parts_; int over_ = -1; bool lift_ = false; ULONGLONG spun_ = 0; void hud_place(); void hud_over(int slot); Look look() const; RectF hud_rect() const; int piece_ = -1, song_ = 0; bool playing_ = false, cap_ = false, down_ = false; int64_t now_ = 0; float s_ = 1;
  std::vector<uint32_t> glass_; RectI glass_rc_; std::string glass_kind_, glass_theme_; int glass_corner_ = -2; std::wstring sig_; Hit drag_; POINT from_{}; RectI rc0_; RectF pc0_;
};
