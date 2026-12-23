// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/bar_view.h"
#include "app/glass.h"
#include "ui/layered.h"
struct BarEvents {
  std::function<void(Cell, bool fresh)> click;                   // fresh: rotița apăsată = fereastră nouă
  std::function<void(Cell, POINT)> cell_menu; std::function<void(POINT)> bar_menu; std::function<void(BarItem, int part)> item;  // part: la muzică 0 înapoi, 1 pauză, 2 înainte
  std::function<void(int from, int to)> reorder; std::function<void(int app)> unpin; std::function<void(int app, std::vector<std::wstring>)> drop;  // app -1: pe bară, deci fixare
  std::function<void(int app, POINT top)> hover; std::function<void(bool)> visible;                 // -1: mouse-ul a plecat; top: punctul de deasupra iconiței
};
// Când se vede bara. Fără ferestre, ca să poată fi probată.
struct BarRules { bool on = true, covered = false, full_screen = false, near_edge = false, held = false, intro = false; BarHide hide = BarHide::Smart; bool visible() const { if (!on || full_screen) return false; if (near_edge || held || intro) return true; return hide == BarHide::Never || (hide == BarHide::Smart && !covered); } };
int insert_slot(const std::vector<float>& middles, float at); void place_pin(std::vector<Pin>&, Pin, int at);  // unde intră un program tras în bară
enum class Drawer { None, Figures, Apps };  // sertarul care se ridică din bară: toate cifrele, sau programele care nu au încăput
class BarWindow {
 public:
  explicit BarWindow(BarEvents e) : ev_(std::move(e)) {} ~BarWindow(); BarWindow(const BarWindow&) = delete;
  void set(const Settings&, bool taskbar_hidden); void apps(std::vector<BarApp>, const Icons*); void update(const Live&); void hold(bool on); void other(bool on); bool visible() const { return rules_.visible(); }  // other: mouse-ul e pe bara de sus, care apare și dispare odată cu asta
  void around(bool covered, bool full_screen); void intro(); void background_changed(); void redraw() { if (slide_ > 0) draw(); }
  const std::vector<BarApp>& list() const { return apps_; } RectI rect() const; RectI item_under(POINT screen) const; POINT inner(POINT screen, float away = 0) const; int slot_at(POINT screen) const; RectI cell_rect(CellKind) const; bool shown() const { return slide_ > 0; } bool shows(BarItem i) const { return shown() && item_fits(plan_, i); } HWND hwnd() const { return w_.hwnd(); } Drawer drawer() const { return open_; }  // rect: zona ocupată, în pixeli, și când e ascunsă; inner: punctul de pe marginea barei dinspre mijlocul ecranului; cell_rect: unde e pe ecran un buton de-al nostru; slot_at: între ce programe fixate cade punctul, -1 dacă e în afara barei
  static constexpr float kRoom = 50, kMargin = 12; void watch(); void mouse_is(std::optional<POINT> p) { fake_ = p; }  // mouse_is: numai în probe
   static float margin(const Settings& s) { return s.bar.side == BarSide::Top && s.notch.on ? 46 : s.bar.side == BarSide::Top && s.top.on ? 36 : kMargin; }  // sus, bara stă sub notch
 private:
  void plan(); void draw(); void place(); void settle(); void step(); void decide(); int cell_at(float x, float y) const; int item_at(float x, float y) const; int pin_slot(float x) const; std::optional<LRESULT> msg(HWND, UINT, WPARAM, LPARAM); POINT top_of(int cell, float away = 22) const; Pt box() const; float along(float x, float y) const; float cross(float x, float y) const; RectI px(RectF) const; bool by_bar(POINT) const; void tip(); void want(Drawer); void pull(Drawer); void draw_drawer(); std::wstring drawer_text() const; std::optional<LRESULT> drawer_msg(HWND, UINT, WPARAM, LPARAM); POINT drawer_from() const;
  BarEvents ev_; Layered w_, edge_, tip_; Settings set_; std::string theme_; std::vector<BarApp> apps_; const Icons* icons_ = nullptr; Live live_; Snapshot none_; BarPlan plan_; BarOut out_; BarLook look_; BarRules rules_; bool tray_hidden_ = false, over_ = false, moving_ = false; float s_ = 1, mouse_ = -1, slide_ = 0; int org_ = 0; BarSide side_ = BarSide::Bottom; RectI mon_, win_; Glass glass_; std::wstring sig_; int down_ = -1, down_item_ = -1; POINT from_{}; bool ticking_ = false, other_ = false, said_ = false; int told_ = -1; Layered pop_; Drawer open_ = Drawer::None, want_ = Drawer::None; bool in_pop_ = false, kept_ = false; int pop_hot_ = -1, pop_down_ = -1; RectI pop_rc_; std::vector<RectF> pop_at_; std::vector<BarItem> pop_items_; std::vector<int> pop_apps_; std::wstring pop_sig_; ULONGLONG away_ = 0; std::optional<POINT> fake_; std::vector<uint32_t> pop_bg_; RectI pop_bg_rc_; std::string pop_bg_theme_; static constexpr UINT kPatience = 300;  // cât așteaptă după ce mouse-ul a plecat, ca o alunecare de o clipă să nu o închidă
};
