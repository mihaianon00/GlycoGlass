// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/apps.h"
#include "app/glass.h"
#include "app/live.h"
#include "app/menu.h"
#include "ui/layered.h"
// Bara subțire de sus: sigla, programul din față cu ferestrele lui, locuri, apoi starea laptopului și ceasul. Notch-ul stă la mijlocul ei.
struct TopItem { enum Kind { Logo, App, Windows, Go, Themes, Glucose, Wifi, Sound, Battery, Search, Control, Clock, Power, Link, Guide, About } kind; std::wstring text; wchar_t glyph = 0; uint32_t color = 0; bool bold = false; RectF r{}; };
inline constexpr float kTopH = 28, kNotchRoom = 400;  // kNotchRoom: loc lăsat liber la mijloc
std::vector<std::pair<float, float>> top_gaps(const std::vector<TopItem>&, float W, float notch);  // locurile fără scris
std::vector<TopItem> top_items(const Live&, const Settings&, const Theme&, const std::wstring& app, float width, float notch);  // ce nu încape lângă notch lipsește; ceasul rămâne
enum class Power;
struct TopEvents { std::function<void(Power)> power; std::function<void()> link, settings, help, guide, about, groups, tips, hud, launcher, notch_today, quit, gallery, windows, raised; std::function<void(bool)> over; std::function<void(const std::string&)> theme; std::function<void(POINT, RectI)> control; std::function<void(const std::wstring&)> files; std::function<void(POINT, RectI)> glucose; std::function<std::vector<BarApp>()> apps; };
class TopBar {
 public:
  explicit TopBar(TopEvents e) : ev_(std::move(e)) {} ~TopBar() { close(); }
  void set(const Settings&, bool room); void live(const Live&, const std::wstring& app); void around(bool covered, bool full_screen); void follow(bool bar_on, bool bar_visible); bool shown() const { return slide_ > 0; }  // follow: apare și dispare odată cu bara de jos
  void background_changed() { glass_.clear(); sig_.clear(); draw(); } void close();  // room: ferestrele mărite îi lasă loc
  HWND hwnd() const { return w_.hwnd(); } RectI rect() const { return rc_; } static bool reserves(const Settings& s) { return s.top.on && s.bar.on && s.bar.hide_taskbar && (!s.top.along || s.bar.hide == BarHide::Never); }  // o bară care se ascunde nu ia loc ferestrelor
 private:
  static constexpr UINT_PTR kSlide = 1, kDwell = 2, kLeave = 3; bool wanted() const; void arm(); void timer(UINT_PTR);
  void draw(); void show(); void press(int i, bool right); std::optional<LRESULT> msg(HWND, UINT, WPARAM, LPARAM); int at(float x) const; RectI box(int i) const;
  TopEvents ev_; Layered w_, edge_; Panel menu_; Settings set_; Live live_; Snapshot none_; std::wstring app_, sig_; std::vector<TopItem> v_; std::vector<uint32_t> glass_; RectI rc_; std::string theme_; float s_ = 1; int hot_ = -1, open_ = -1, last_ = -1; ULONGLONG shut_ = 0; bool bar_on_ = false, bar_ = false, near_ = false, armed_ = false; ULONGLONG trip_ = 0; float slide_ = 0; bool room_ = false, covered_ = false, full_ = false, in_ = false;
};
