// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
#include <optional>
inline constexpr int kMinW = 160, kMinH = 80;
RectI resize(RectI rc, int handle, int dx, int dy, int min_w, int min_h, int grid);  // mânere: 0 stânga-sus, apoi în sensul acelor de ceas; grid 0 = liber
RectI move_by(RectI rc, int dx, int dy, int grid);
RectI keep_on_screen(RectI rc, RectI screen);
bool can_place(const Widget&, RectF where, int ignore = -1);
bool place_piece(Widget&, PieceKind, RectF where);
void add_piece(Widget&, PieceKind);                 // caută un loc liber; dacă nu e, mărește widgetul în jos
bool move_piece(Widget&, size_t index, RectF where);
void remove_piece(Widget&, size_t index);
int find_piece(const Widget&, PieceKind);           // -1 = nu e
std::string new_widget_id(const Settings&);
class UndoStack {
 public:
  void push(const Settings& s) { if (!v_.empty() && v_.back() == s) return; v_.push_back(s); if (v_.size() > 50) v_.erase(v_.begin()); }
  std::optional<Settings> undo() { if (v_.empty()) return {}; auto s = std::move(v_.back()); v_.pop_back(); return s; }
  bool empty() const { return v_.empty(); }
 private:
  std::vector<Settings> v_;
};
