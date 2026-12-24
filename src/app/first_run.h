// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/fetch_types.h"
#include "core/strings_ro.h"
#include "app/phone_guide.h"
#include "app/theme_view.h"
#include "ui/panel.h"
// Prima pornire: câte o întrebare pe ecran, ca asistentul de configurare al unui calculator nou. Fără fereastră, ca să poată fi testată.
inline constexpr float kFirstW = 900, kFirstH = 640;
class FirstRun {
 public:
  enum Page { Hello, Terms, Insulin, Source, Numbers, Alarms, Person, Looks, Ready, kPages };
  struct Deps {
    std::function<void(const Settings&)> save; std::function<bool(const std::string&)> save_key; std::function<bool()> has_key;
    std::function<void(std::string url)> test;  // răspunsul vine prin tested()
    std::function<void(float volume)> listen; std::function<void(Settings)> done; std::function<void()> refresh;
    std::function<std::string()> paste; std::function<void()> ask_group; std::function<bool()> autostart; std::function<void(bool)> set_autostart; std::function<void(bool english)> language;
    PhoneGuide::Deps phone;  // fără phone.find, pagina arată numai Nightscout
  };
  FirstRun(Settings s, Deps d, int from = -1, bool one = false) : s_(std::move(s)), d_(std::move(d)), step_(std::clamp(from >= 0 ? from : s_.setup_step, 0, int(kPages) - 1)), one_(one), accepted_(s_.terms >= ro::kTerms), guide_(s_.phone, s_.mmol, guide_deps()) { by_phone_ = s_.phone.on && s_.ns_url.empty(); if (from < 0 && !accepted_ && step_ > Terms) step_ = Terms; }  // fără acord nu se trece mai departe  // one: numai pagina asta, apoi gata
  void by_phone(bool on) { by_phone_ = on; } void build(Ui&); void tested(const FetchResult&); PhoneGuide& guide() { return guide_; } int step() const { return step_; } bool refused() const { return step_ == Terms && s_.terms < ro::kTerms; } const Settings& settings() const { return s_; }
 private:
  PhoneGuide::Deps guide_deps() { auto g = d_.phone; g.save = [this] { d_.save(s_); }; g.refresh = [this] { d_.refresh(); }; return g; } void go(int step); void finish(); void address(const std::string&); void tryout(); bool can_continue() const;
  void hello(Ui&); void terms(Ui&); void insulin(Ui&); void source(Ui&); void answer(Ui&, RectF); void numbers(Ui&); void alarms(Ui&); void person(Ui&); void looks(Ui&); void ready(Ui&);
  Settings s_; Deps d_; int step_; bool one_, accepted_; bool busy_ = false, own_values_ = false, want_key_ = false, result_ok_ = false, by_phone_ = false; PhoneGuide guide_; std::wstring result_, big_; Gallery pics_;
};
bool thresholds_ok(const AlarmConfig&);
std::wstring fetch_text(const FetchResult&, bool mmol);  // „Merge. Ultima valoare: 142” sau motivul
struct Pasted { std::string url, key; }; Pasted read_address(const std::string& text);  // scoate adresa (și cheia din ea) dintr-un text lipit, oricum ar veni
