// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/bar_window.h"
#include "app/desktop_watch.h"
#include "app/icon_store.h"
#include "app/preview.h"
#include "core/runtime.h"
#include "core/taskbar.h"
#include "app/menu.h"
#include "ui/panel.h"
enum class AppStep { Launch, Show, Hide, Next };
AppStep app_step(size_t windows, bool active, bool fresh);  // ce face un click pe o iconiță
struct DockEvents { std::function<void()> assistant;
  std::function<void(std::function<void(Settings&)>)> change; std::function<void()> edit, quit, notch_today, notch_control, timer; std::function<void(POINT)> glucose; std::function<void(int)> media; std::function<void(POINT)> control; std::function<void()> hud; std::function<void()> launcher; std::function<void(std::wstring)> files; std::function<void()> windows, gallery, to_windows; std::function<void(bool)> bars; std::function<void(const std::wstring& name, const std::wstring& target)> used;  // used: programul care tocmai a ajuns în față; launcher, files: ferestrele noastre; windows: s-a schimbat ceva pe birou
};
// Leagă bara de ferestre, de bara Windows, de meniuri și de miniaturi.
class Dock {
 public:
  Dock(const RunOptions&, DockEvents); ~Dock(); static RectI area(const Settings&); Dock(const Dock&) = delete;
  void set(const Settings&, bool editing); void live(const Live&); void display_changed(); void keep() { if (!peeking_ && taskbar_.hidden_by_us()) tray(); } void close(); void hold(bool on) { bar_.hold(on); } void check_assistant();
  DesktopWatch& watch() { return *watch_; } BarWindow& bar() { return bar_; } const std::vector<BarApp>& apps() const { return apps_; } std::wstring front_name() const { for (auto& a : apps_) if (a.active) return a.name; return {}; } bool assistant_ok() const { return assistant_ok_; } void open_assistant(); static bool open_uri(const wchar_t*); void start(const std::wstring& target);  // pornește programul sau îl aduce în față
 private:
  static constexpr UINT kAlive = WM_APP + 2; std::optional<LRESULT> msg(UINT, WPARAM, LPARAM); void windows(); void around(); void rebuild(); void load_icons(); void take_icons(); Picture dress(const std::wstring& key, Picture) const; std::string own_for(const BarApp&) const; bool badges(); void tray(); void peek(); void click(Cell, bool); void cell_menu(Cell, POINT); void bar_menu(POINT); void item(BarItem, int); void start_app(const std::wstring& target, const std::wstring& file = L"", int pin = -1); void pop(POINT, std::vector<MenuRow>);
  RunOptions opt_; IconStore store_; DockEvents ev_; Settings set_; bool editing_ = false; Layered sink_; Taskbar taskbar_; BarWindow bar_; Preview preview_; Panel menu_; std::unique_ptr<DesktopWatch> watch_; std::vector<KnownPin> pins_; std::map<std::wstring, AppId> ids_; std::vector<BarApp> apps_; Icons icons_; std::map<std::wstring, bool> asked_; std::map<std::wstring, std::wstring> names_, wait_; std::vector<HANDLE> helpers_; bool peeking_ = false, assistant_ok_ = false, closing_ = false; int away_ = 0; int64_t asked_at_ = 0; bool shown_once_ = false; std::shared_ptr<const Notices> notices_; std::wstring front_key_; int icon_px_ = 0; std::string dressed_;
};
