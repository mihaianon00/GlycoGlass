// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "core/edit_ops.h"
static const RectI B{160, 160, 320, 320};
TEST(edit_handles) {
  CHECK(resize(B, 0, -32, -16, 160, 80, 16) == RectI{128, 144, 352, 336}); CHECK(resize(B, 1, 99, -16, 160, 80, 16) == RectI{160, 144, 320, 336}); CHECK(resize(B, 2, 32, -16, 160, 80, 16) == RectI{160, 144, 352, 336}); CHECK(resize(B, 3, 32, 99, 160, 80, 16) == RectI{160, 160, 352, 320});
  CHECK(resize(B, 4, 32, 16, 160, 80, 16) == RectI{160, 160, 352, 336}); CHECK(resize(B, 5, 99, 16, 160, 80, 16) == RectI{160, 160, 320, 336}); CHECK(resize(B, 6, -32, 16, 160, 80, 16) == RectI{128, 160, 352, 336}); CHECK(resize(B, 7, -32, 99, 160, 80, 16) == RectI{128, 160, 352, 320});
}
TEST(edit_min_size_keeps_other_side) { CHECK(resize(B, 4, -999, -999, 160, 80, 16) == RectI{160, 160, 160, 80}); CHECK(resize(B, 0, 999, 999, 160, 80, 16) == RectI{320, 400, 160, 80}); }
TEST(edit_grid) { CHECK(resize(B, 3, 13, 0, 160, 80, 16).w == 336); CHECK(resize(B, 3, 13, 0, 160, 80, 0).w == 333); CHECK(move_by(B, 13, -3, 16) == RectI{176, 160, 320, 320}); CHECK(move_by(B, 13, -3, 0) == RectI{173, 157, 320, 320}); }
TEST(edit_back_on_screen) { RectI s{0, 0, 1536, 912}; CHECK(keep_on_screen({5000, -900, 320, 320}, s) == RectI{1216, 0, 320, 320}); CHECK(keep_on_screen(B, s) == B); CHECK(keep_on_screen({0, 0, 9000, 320}, s).w == 1536); CHECK(keep_on_screen({-3000, 100, 320, 320}, {-1920, 0, 1920, 1080}).x == -1920); }
TEST(edit_overlap_refused) { Widget w; CHECK(place_piece(w, PieceKind::Value, {0, 0, .5f, .5f})); CHECK(!place_piece(w, PieceKind::Delta, {.4f, .4f, .3f, .3f})); CHECK(place_piece(w, PieceKind::Delta, {.5f, 0, .5f, .5f})); CHECK(!place_piece(w, PieceKind::Iob, {.8f, .6f, .3f, .3f})); CHECK(w.pieces.size() == 2); CHECK(!move_piece(w, 1, {.3f, .3f, .4f, .4f})); CHECK(move_piece(w, 1, {.55f, .1f, .45f, .5f})); }
TEST(edit_add_finds_room_or_grows) {
  auto w = default_layout(Therapy::Pens)[0]; int h = w.rc.h; float value_px = w.pieces[1].rc.h * h; add_piece(w, PieceKind::Iob); CHECK(w.rc.h > h); int i = find_piece(w, PieceKind::Iob); CHECK(i >= 0); CHECK(approx(w.pieces[1].rc.h * w.rc.h, value_px, 1.5));
  for (int k = 0; k < kPieceKinds; ++k) if (find_piece(w, PieceKind(k)) < 0) add_piece(w, PieceKind(k)); CHECK(w.pieces.size() == size_t(kPieceKinds)); for (size_t a = 0; a < w.pieces.size(); ++a) CHECK(can_place(w, w.pieces[a].rc, int(a)));
}
TEST(edit_undo) { Settings s; s.widgets = default_layout(Therapy::Pens); auto a = s; UndoStack u; CHECK(!u.undo()); u.push(s); s.widgets[0].rc.x += 16; auto b = s; u.push(s); add_piece(s.widgets[0], PieceKind::Iob); auto c = s; u.push(s); remove_piece(s.widgets[0], 0); CHECK(u.undo() == c); CHECK(u.undo() == b); CHECK(u.undo() == a); CHECK(!u.undo()); }
TEST(edit_undo_limit) { UndoStack u; Settings s; for (int i = 0; i < 70; ++i) { s.target_hi = 180 + i; u.push(s); } int n = 0; while (u.undo()) ++n; CHECK(n == 50); }
TEST(edit_ids_unique) { Settings s; s.widgets = default_layout(Therapy::Pens); for (int i = 0; i < 5; ++i) { Widget w; w.id = new_widget_id(s); for (auto& x : s.widgets) CHECK(x.id != w.id); s.widgets.push_back(w); } }
