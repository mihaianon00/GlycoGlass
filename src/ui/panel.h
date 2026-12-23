// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
#include "ui/layered.h"
// Comenzi desenate de noi. Ui trăiește un singur desen; Panel e fereastra care îl arată.
class Ui {
 public:
  enum Kind { Click, Slide, Field };
  struct Hot { std::wstring name; RectF r; Kind kind = Click; std::function<void()> click; std::function<void(double, bool)> slide; double lo = 0, hi = 1, step = 1, val = 0; std::function<void(std::string)> text; std::string initial; bool password = false; std::function<void()> right, drag, enter; };  // drag: a început tragerea cu mouse-ul
  Ui(Canvas& canvas, const Theme& th, int focused = -1, int hovered = -1) : c(canvas), t(th), focus(focused), hover(hovered) {}
  Canvas& c; Theme t; int focus, hover; std::vector<Hot> hots;
  bool hot() const { return int(hots.size()) == hover; }           // mouse-ul e pe comanda care urmează să fie adăugată
  void right(std::function<void()> f) { if (!hots.empty()) hots.back().right = std::move(f); }  // click dreapta pe ultima comandă
  void on_enter(std::function<void()> f) { if (!hots.empty()) hots.back().enter = std::move(f); }  // Enter în ultimul câmp
  void text(const std::wstring&, RectF, float size = 14, int weight = 500, uint32_t color = 0, Align h = Align::Left, bool wrap = false);
  void button(RectF, const std::wstring&, bool primary, std::function<void()>);
  void choice(RectF, const std::wstring&, bool selected, std::function<void()>);
  void toggle(RectF, const std::wstring&, bool on, std::function<void(bool)>, const std::wstring& name = L"");
  void slider(RectF, const std::wstring&, const std::wstring& shown, double v, double lo, double hi, double step, std::function<void(double, bool)>);
  void field(RectF, const std::wstring& label, const std::string& value, bool password, const std::wstring& hint, std::function<void(std::string)>);
  void area(RectF, const std::wstring& name, std::function<void()>);  // zonă de click fără desen
  bool press(const std::wstring& name);                               // pentru teste și tastatură
  bool slide(const std::wstring& name, double v); bool type(const std::wstring& name, const std::string&);
 private:
  void add(Hot);
};
bool press_outside(POINT, RectI panel, RectI anchor);
class Panel {
 public:
  using Build = std::function<void(Ui&)>;
  ~Panel() { close(); }
  void open(const wchar_t* title, RectI px, float scale, Theme, std::vector<uint32_t> background, Build, std::function<void()> on_escape);
  struct Opt { bool movable = true, focus = true, light = false; std::function<void(bool)> hover; std::function<void(int)> wheel; std::function<void(POINT)> right; RectI anchor{}; };  // light: se închide când apeși în altă parte sau pe Esc, și fără focus; anchor: butonul care a deschis-o se ocupă singur de a doua apăsare
  void open(const wchar_t* title, RectI px, float scale, Theme, std::vector<uint32_t> background, Build, std::function<void()> on_escape, Opt);
  void place(RectI px, std::vector<uint32_t> background, BYTE alpha = 255);  // altă mărime, aceeași fereastră
  bool busy() const;  // mouse-ul trage ceva
  void write_in_first();  // cursorul direct în primul câmp
  void refresh(); void close(); bool is_open() const { return w_.hwnd() != nullptr; } HWND hwnd() const { return w_.hwnd(); }
 private:
  std::optional<LRESULT> msg(HWND, UINT, WPARAM, LPARAM); void run(Ui::Hot, double fx, bool done); void edit(const Ui::Hot&); void end_edit(bool keep);
  static LRESULT CALLBACK edit_proc(HWND, UINT, WPARAM, LPARAM);
  Layered w_; RectI rc_; float s_ = 1; Theme t_; std::vector<uint32_t> bg_; Build build_; std::function<void()> esc_; std::vector<Ui::Hot> hots_; int focus_ = -1, drag_ = -1, hover_ = -1; Opt o_; BYTE alpha_ = 255; bool moving_ = false, inside_ = false, held_ = true; POINT grab_{};
  HWND box_ = nullptr; HFONT font_ = nullptr; HBRUSH brush_ = nullptr; Ui::Hot field_;
};
