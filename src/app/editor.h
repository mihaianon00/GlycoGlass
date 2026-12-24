// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/first_run.h"
#include "app/theme_view.h"
#include "core/edit_ops.h"
// Modul de editare: copia de lucru, pașii înapoi și panoul din dreapta.
class Editor {
 public:
  struct Deps {
    std::function<void(const Settings&)> preview, finish; std::function<void()> cancel, refresh, listen_stop; std::function<void(float)> listen; std::function<void(std::string)> test;
    std::function<bool(const std::string&)> save_key; std::function<bool()> has_key; std::function<void(const std::string&)> export_to; std::function<std::optional<std::string>()> import_from;
    std::function<bool()> autostart; std::function<void(bool)> set_autostart;
    std::function<void()> song; std::function<bool()> song_on, wall_ok; std::function<std::wstring()> fx_note; std::function<RectI()> area; std::function<void()> setup, data, tips, stars, terms, phone; std::function<void(int force, float volume)> try_alarm; std::function<void(bool english)> language;  // temele: melodia, dacă fundalul se poate schimba, de ce nu se văd efectele, ecranul
  };
  Editor(Settings s, size_t widget, Deps d, int tab = 0) : before_(s), cur_(std::move(s)), sel_(widget), tab_(tab), d_(std::move(d)) {}
  void build(Ui&); void tested(const FetchResult&);
  const Settings& settings() const { return cur_; } size_t selected() const { return sel_; } int piece() const { return piece_; }
  void select(size_t widget, int piece); void change(std::function<void(Settings&)>, bool step = true); void begin_drag() { undo_.push(cur_); }  // tragerea e un singur pas înapoi
  bool undo(); void finish(); void remove_selected_piece(size_t widget, size_t piece);
 private:
  void pieces(Ui&); void look(Ui&); void alarms(Ui&); void data(Ui&); void bar(Ui&); void notch(Ui&); void themes(Ui&); void hud(Ui&); void icons(Ui&); void kids(Ui&, float y); void game(Ui&, float y); void whole(std::function<void(Settings&)>, bool done); void confirm(Ui&); Widget& w() { return cur_.widgets[sel_]; }
  Settings before_, cur_; size_t sel_; int piece_ = -1, tab_ = 0, slot_ = 0; Deps d_; UndoStack undo_; bool asking_ = false, sliding_ = false; std::wstring note_; std::vector<uint32_t> thumb_[kThemes]; std::string worn_[kThemes]; std::vector<std::vector<uint32_t>> backs_;
};
