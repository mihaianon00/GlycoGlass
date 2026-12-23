// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/apps.h"
#include "core/launch_model.h"
#include "core/recent.h"
#include "core/runtime.h"
#include "core/theme.h"
#include "ui/canvas.h"
#include <map>
// Lansatorul pe tot ecranul. View ține starea și desenează; fereastra e un proces separat, ca bara să nu crească.
class LaunchView {
 public:
  LaunchView(float w, float h) : w_(w), h_(h) {}
  void apps(std::vector<LaunchApp>); void recent(std::vector<Used> v) { recent_ = std::move(v); again(); }  // primul rând din „Toate”; locurile goale rămân goale
  const Picture* icon_of(const std::wstring& t) const { auto i = icons_.find(t); return i == icons_.end() || i->second.empty() ? nullptr : &i->second; } void icon(const std::wstring& target, Picture p) { icons_[target] = std::move(p); }
  void type(const std::wstring&); void erase(); void clear() { query_.clear(); again(); } void category(LaunchCat c) { cat_ = c; query_.clear(); again(); } void next_category(int step); void page(int p); void move(int dx, int dy);
  enum Kind { None, App, Category, Dot, PowerKey, Search }; struct Hit { Kind kind = None; int i = -1; bool operator==(const Hit&) const = default; };
  Hit at(float x, float y) const; bool hover(Hit);  // adevărat: trebuie redesenat
  const LaunchApp* selected() const; const LaunchApp* app(int i) const { return i >= 0 && size_t(i) < shown_.size() && shown_[size_t(i)] >= 0 ? &all_[size_t(shown_[size_t(i)])] : nullptr; } std::optional<double> result() const { return calculate(query_); }
  const std::wstring& query() const { return query_; } int page() const { return page_; } int pages() const; LaunchCat category() const { return cat_; } size_t count() const { return shown_.size(); } std::vector<std::wstring> on_page() const;  // țintele de pe pagină, pentru iconițe
  void draw(Canvas&, const Theme&, bool caret = true) const; int per_page() const { return kCols * rows(); }
 private:
  static constexpr int kCols = 7; std::vector<Used> recent_; bool row_ = false; int rows() const; RectF cell(int slot) const; RectF chip(int) const; RectF search() const { return {w_ / 2 - 230, 62, 460, 44}; } RectF power() const { return {w_ - 150, 62, 112, 40}; } RectF dot(int) const; void again();
  float w_, h_; std::vector<LaunchApp> all_; std::vector<int> shown_; std::map<std::wstring, Picture> icons_; std::wstring query_; LaunchCat cat_ = LaunchCat::All; int page_ = 0, sel_ = -1; Hit hot_;
};
int run_launcher(const RunOptions&);
inline std::wstring launcher_title(bool demo) { return demo ? L"Lansator demo" : L"Lansator"; }
