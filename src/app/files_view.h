// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/apps.h"
#include "core/files_model.h"
#include "core/theme.h"
#include "ui/canvas.h"
#include "ui/symbols.h"
#include <map>
struct Place { std::wstring name; std::filesystem::path path; Sym sym; bool head = false; };  // head: titlu de grup
inline constexpr wchar_t kLaptopPath[] = L"::laptop", kBinPath[] = L"::cos";
// Fereastra de fișiere, fără fereastră: ce se vede, unde se apasă, cum se desenează.
class FilesView {
 public:
  enum Kind { None, Drag, Close, Min, Max, PlaceRow, Back, Next, ViewGrid, ViewList, NewDir, Search, Item, Head, CrumbAt, Scroll, Empty }; struct Hit { Kind kind = None; int i = -1; bool operator==(const Hit&) const = default; };
  void size(float w, float h) { w_ = w; h_ = h; scroll(0); } void places(std::vector<Place> p) { places_ = std::move(p); }
  void load(const std::filesystem::path&, std::vector<FileEntry>, bool failed); void status(std::wstring s) { free_ = std::move(s); } void trail(bool back, bool next) { back_ = back; next_ = next; }
  Hit at(float x, float y) const; bool hover(Hit h) { if (h == hot_) return false; hot_ = h; return true; }
  void sort(FileSort); void order(FileSort s, bool down) { by_ = s; down_ = down; arrange(); } FileSort sort_by() const { return by_; } bool down() const { return down_; } void grid(bool g) { grid_ = g; scroll(0); } bool grid() const { return grid_; }
  void query(const std::wstring&); const std::wstring& query() const { return query_; } bool searching = false;
  Picked picked; int count() const { return int(shown_.size()); } const FileEntry* item(int i) const { return i >= 0 && size_t(i) < shown_.size() ? &all_[size_t(shown_[size_t(i)])] : nullptr; } std::vector<std::wstring> chosen() const; int find(const std::wstring& name) const; int jump(wchar_t c) const;  // prima intrare care începe cu litera
  void step(int dx, int dy, bool shift); void show(int i); bool scroll(float by); void scroll_to(float part); RectF rect_of(int i) const; std::vector<int> visible() const; std::vector<int> inside(RectF band) const;
  void picture(const std::wstring& path, Picture p) { pics_[path] = std::move(p); } bool wants(const std::wstring& path) { return pics_.try_emplace(path).second; } void forget() { pics_.clear(); }
  void draw(Canvas&, const Theme&, const Picture& tinted_folder, bool active, int drop, const RectF* band, bool caret) const; const std::filesystem::path& dir() const { return dir_; } const std::vector<Crumb>& trail_names() const { return crumbs_; } RectF name_box(int i) const;
  static constexpr float kLamps = 80, kSide = 204, kHeadH = 56, kFoot = 34;
 private:
  void arrange(); RectF body() const { return {kSide + 8, kHeadH + (grid_ ? 0.f : 30.f), w_ - kSide - 14, h_ - kHeadH - kFoot - (grid_ ? 0.f : 30.f)}; } int cols() const { return std::max(1, int(body().w / kCellW)); } float full() const; RectF row(int i) const; RectF search() const { return {w_ - kLamps - 192, 12, 178, 32}; } RectF lamp(int k) const { static const float x[] = {37, 85, 61}; return {w_ - x[k], 16, 22, 22}; } RectF tool(int k) const; std::vector<RectF> crumb_rects() const; RectF thumb() const;
  static constexpr float kCellW = 118, kCellH = 128, kRowH = 30;
  float w_ = 980, h_ = 600, top_ = 0; std::filesystem::path dir_; std::vector<FileEntry> all_; std::vector<int> shown_; std::vector<Place> places_; std::vector<Crumb> crumbs_; std::map<std::wstring, Picture> pics_; std::wstring query_, free_; FileSort by_ = FileSort::Name; bool down_ = false, grid_ = true, back_ = false, next_ = false, failed_ = false; Hit hot_;
};
