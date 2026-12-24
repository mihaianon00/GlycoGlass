// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/protocol.h"
#include "core/settings.h"
#include "guard/history.h"
#include <functional>

class Engine {
 public:
  using Fetch = std::function<FetchResult(int64_t since_ms)>;
  Engine(Settings, History, Fetch);
  Snapshot step(int64_t now_ms);        // citește dacă e timpul, apoi decide alarma
  // Citire pe alt fir: o rețea lentă nu ține pe loc alarmele. Cu Fetch gol, step() nu citește singur.
  std::optional<int64_t> begin_fetch(int64_t now_ms);
  void finish_fetch(const FetchResult&, int64_t now_ms);
  void set_extras(const Extras& e) { extras_ = e; }  // vin separat, ca glicemia să nu le aștepte
  void on_resume(int64_t now_ms);       // laptop trezit din somn
  void clock_moved(int64_t by_ms, int64_t now_ms);  // ora a fost corectată sau schimbată de om; duratele începute rămân întregi
  void reload(Settings);
  void apply(Command, int64_t now_ms);
  int64_t next_due_ms() const { return due_; }

 private:
  Settings set_; History hist_; Fetch fetch_; AlarmEngine alarm_; LowHelp help_;
  bool started_ = false, helping_ = false, full_ = true, busy_ = false, drop_ = false, doubt_ = false;
  int64_t due_ = 0, done_at_ = 0; int fails_ = 0;
  Extras extras_; FetchStatus source_ = FetchStatus::Offline; From from_ = From::Nightscout;
};
