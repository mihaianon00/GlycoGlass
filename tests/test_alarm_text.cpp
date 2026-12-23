// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "core/demo.h"
#include "core/format_ro.h"
#include "core/restart_budget.h"
#include "core/strings_ro.h"
#include "core/language.h"
#include "guard/alarm_text.h"
#include <windows.h>
#include <set>
static bool has(const std::wstring& a, const std::wstring& b) { return a.find(b) != a.npos; }
static Snapshot snap(AlarmKind k, int v, int stage = 3) { Snapshot s; s.last24h = {{at(100), v, Trend::Flat}}; s.fresh = Freshness::Fresh; s.delta = -6; s.source = FetchStatus::Ok; s.alarm = {k, stage, 0, false}; if (k == AlarmKind::Low || k == AlarmKind::VeryLow) s.low = LowView{LowStep::TakeCarbs, 0, 1, v < 54}; return s; }
static CardText card(const Snapshot& s, SoundResult r = SoundResult::Playing, Settings set = {}) { return card_text(s, set, r, at(101)); }
TEST(card_none_is_hidden) { CHECK(card(snap(AlarmKind::None, 110)).kind == CardText::Hidden); }
TEST(card_every_kind_has_title) { std::set<std::wstring> t; for (auto k : {AlarmKind::High, AlarmKind::VeryHigh, AlarmKind::NoData, AlarmKind::FallingFast, AlarmKind::Low, AlarmKind::VeryLow}) { auto c = card(snap(k, 100)); CHECK(!c.title.empty() && !c.buttons.empty()); t.insert(c.title); } CHECK(t.size() == 6); }
TEST(card_low) { auto c = card(snap(AlarmKind::Low, 68)); CHECK(c.kind == CardText::LowCard); CHECK(c.value == L"68"); CHECK(has(c.detail, L"−6 mg/dL")); CHECK(has(c.detail, fill(ro::kAgo, L"1 min"))); CHECK(c.active_step == 1); CHECK(c.buttons.size() == 2 && c.buttons[0].cmd == Command::TookCarbs); CHECK(c.note == ro::kNotUrgent); }
TEST(card_very_low_is_urgent) { auto c = card(snap(AlarmKind::VeryLow, 50)); CHECK(c.note == ro::kUrgent && c.red); }
TEST(card_no_sound_is_said) { CHECK(has(card(snap(AlarmKind::Low, 68), SoundResult::NoDevice).detail, ro::kNoSound)); CHECK(has(card(snap(AlarmKind::High, 268), SoundResult::Muted).detail, ro::kNoSound)); CHECK(!has(card(snap(AlarmKind::Low, 68)).detail, ro::kNoSound)); }
TEST(card_snoozed_hides) { auto s = snap(AlarmKind::High, 260); s.alarm.snoozed = true; CHECK(card(s).kind == CardText::Hidden); auto l = snap(AlarmKind::Low, 65); l.alarm.snoozed = true; CHECK(card(l).kind == CardText::Hidden); }
TEST(card_waiting_is_small) { auto s = snap(AlarmKind::Low, 65); s.alarm.snoozed = true; s.low = LowView{LowStep::Waiting, 700, 1, false}; auto c = card(s); CHECK(c.kind == CardText::Pill); CHECK(has(c.title, L"12 min")); }
TEST(card_waiting_urgent_still_says_help) { auto s = snap(AlarmKind::VeryLow, 50); s.alarm.snoozed = true; s.low = LowView{LowStep::Waiting, 700, 1, true}; auto c = card(s); CHECK(c.kind == CardText::Pill && has(c.detail, L"112")); }
TEST(card_done_and_recheck) { auto s = snap(AlarmKind::None, 82); s.low = LowView{LowStep::Done, 0, 1, false}; CHECK(has(card(s).title, L"82")); s.low = LowView{LowStep::Recheck, 0, 1, false}; CHECK(card(s).title == ro::kWaitingValue); }
TEST(card_discreet_has_no_number) { Settings set; set.widgets = default_layout(Therapy::Pens); set.widgets[0].discreet = true; auto c = card(snap(AlarmKind::Low, 68), SoundResult::Playing, set); CHECK(c.value == ro::kHidden); CHECK(!has(c.title + c.detail, L"6")); auto s = snap(AlarmKind::NoData, 268); c = card(s, SoundResult::Playing, set); CHECK(!has(c.title + c.detail, L"268")); auto f = snap(AlarmKind::FallingFast, 99); f.predict = 77; CHECK(!has(card(f, SoundResult::Playing, set).detail, L"77")); }
TEST(card_no_data_reason) { auto s = snap(AlarmKind::NoData, 110); s.source = FetchStatus::Offline; CHECK(has(card(s).detail, ro::kOffline)); s.source = FetchStatus::Denied; CHECK(has(card(s).detail, ro::kDenied)); s.last24h.clear(); s.source = FetchStatus::Ok; CHECK(has(card(s).detail, ro::kNever)); }
TEST(card_never_talks_about_dose) { for (int k = 1; k <= 6; ++k) { auto c = card(snap(AlarmKind(k), 100)); auto t = c.title + c.detail + c.note; CHECK(!has(t, L"doz") && !has(t, L"insulin")); } }
TEST(card_mmol) { Settings set; set.mmol = true; auto c = card(snap(AlarmKind::Low, 68), SoundResult::Playing, set); CHECK(c.value == std::wstring(L"3") + decimal_sign() + L"8"); CHECK(has(c.detail, L"mmol/L")); }
TEST(tones_differ) { std::set<std::vector<int>> t; for (int k = 1; k <= 6; ++k) { std::vector<int> v; for (auto& n : tone_for(AlarmKind(k)).notes) { v.push_back(int(n.hz)); v.push_back(n.ms); } CHECK(!v.empty()); t.insert(v); } CHECK(t.size() == 6); CHECK(tone_for(AlarmKind::VeryLow).repeat_ms < tone_for(AlarmKind::High).repeat_ms); }
TEST(tone_is_limited_and_soft_at_ends) { auto s = render_tone(tone_for(AlarmKind::VeryLow), 1.0f, 48000); float m = 0; for (float x : s) m = std::max(m, std::fabs(x)); CHECK(m > .3f && m <= 1.0f); CHECK(std::fabs(s.front()) < .01f && std::fabs(s.back()) < .01f); auto q = render_tone(tone_for(AlarmKind::VeryLow), 0.1f, 48000); float n = 0; for (float x : q) n = std::max(n, std::fabs(x)); CHECK(n < m * .2f); }
TEST(sound_nearly_silent_run) { auto r = play_once(AlarmKind::Low, 0.0005f); CHECK(r == SoundResult::Playing || r == SoundResult::Muted || r == SoundResult::NoDevice); Sleep(300); stop_alarm(); std::printf("  sunet: %s\n", r == SoundResult::Playing ? "merge" : r == SoundResult::Muted ? "oprit in Windows" : "fara boxe"); }
TEST(restart_budget) { RestartBudget b; for (int i = 0; i < 5; ++i) CHECK(b.allow(i * 1000)); CHECK(!b.allow(6000)); CHECK(b.allow(3'600'000)); }
TEST(text_formats) { CHECK(minutes_text(at(2)) == L"2 min"); CHECK(minutes_text(at(0.4)) == L"0 min"); CHECK(minutes_text(at(200)) == L"3 h"); CHECK(minutes_text(at(1440 * 6 + 60 * 4)) == (speak_english() ? L"6 d 4 h" : L"6 z 4 h")); CHECK(delta_text(-4, false) == L"−4"); CHECK(delta_text(4, false) == L"+4"); CHECK(delta_text(0, false) == L"0"); CHECK(delta_text(-4, true) == std::wstring(L"−0") + decimal_sign() + L"2"); CHECK(number_ro(2.1, 1) == std::wstring(L"2") + decimal_sign() + L"1"); CHECK(number_ro(4, 1) == L"4"); CHECK(number_ro(0.85, 2) == std::wstring(L"0") + decimal_sign() + L"85"); }
TEST(demo_data) {
  int64_t n = 1'790'000'000'000; auto last = [&](const char* s) { auto r = demo_fetch(s, n, n - at(1440), n); CHECK(!r.readings.empty()); return r.readings.empty() ? Reading{} : r.readings.back(); };
  CHECK(last("very_low").mgdl < 54); CHECK(last("low").mgdl < 70 && last("low").mgdl >= 54); CHECK(last("high").mgdl > 250); CHECK(n - last("old").t_ms > at(15)); CHECK(last("steady").mgdl == 142); CHECK(n - last("steady").t_ms < at(5)); CHECK(is_demo_name("falling") && !is_demo_name("x"));
  auto f = demo_fetch("falling", n, n - at(1440), n); AlarmEngine e{AlarmConfig{}}; CHECK(e.tick(f.readings, n).kind == AlarmKind::FallingFast);
}
