// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/editor.h"
#include "app/pieces.h"
#include "core/format_ro.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include "core/trend.h"
#include "core/runtime.h"
#include "guard/alarm_text.h"
#include "guard/alarm_window.h"
static Snapshot now_at(int64_t now, int mgdl, AlarmKind k) { Snapshot s; for (int i = 40; i >= 0; --i) s.last24h.push_back({now - i * 300'000 - 60'000, mgdl + i / 2, Trend::FortyFiveDown}); s.last24h.back().mgdl = mgdl; s.delta = -4; s.alarm.kind = k; s.alarm.level = k == AlarmKind::VeryLow ? 3 : 2; s.source = FetchStatus::Ok; s.fresh = Freshness::Fresh; return s; }
TEST(care_carbs_are_the_doctors) {  // programul nu mai spune tuturor 15 g
  Settings s; s.widgets = default_layout(Therapy::Pens); auto a = carb_words(s); CHECK(a.take == ro::kTake && a.how == ro::kTakeHow && a.took == ro::kTook); CHECK(a.take.find(L"15") == a.take.npos && a.took.find(L"15") == a.took.npos); s.theme = "copii"; s.fx.holidays = false; CHECK(carb_words(s).how == ro::kTakeKid); s.low_carbs = 8; a = carb_words(s); CHECK(a.take.find(L"8 g") != a.take.npos && a.took.find(L"8 g") != a.took.npos && a.how.find(L"60 ml") != a.how.npos); s.low_carbs = 15; CHECK(carb_words(s).how.find(L"120 ml") != std::wstring::npos);
  TmpDir q; CHECK(save_settings(q.p, s) && load_settings(q.p).low_carbs == 15); s.low_carbs = 900; save_settings(q.p, s); CHECK(load_settings(q.p).low_carbs == 0); }
TEST(care_phone_rings_only_when_phone_is_the_source) {
  AlarmConfig c; CHECK(!c.phone_rings); auto same = heard_with(c, true); CHECK(same == c); c.phone_rings = true; CHECK(heard_with(c, false) == c);  // din Nightscout sună și laptopul
  auto h = heard_with(c, true); CHECK(h.very_low.sound && h.no_data.sound); for (auto* r : {&h.low, &h.high, &h.very_high, &h.falling, &h.rising}) CHECK(!r->sound && r->on); for (auto k : {AlarmKind::Low, AlarmKind::High, AlarmKind::VeryHigh, AlarmKind::FallingFast, AlarmKind::RisingFast}) { auto l = look_of({k, 3, 0, false, 2}, h); CHECK(l.sound == 0 && l.edge > 0); CHECK(look_of({k, 3, 0, false, 2}, heard_with(c, false)).sound > 0); } for (int f = 0; f < 3; ++f) { h.force = f; CHECK(look_of({AlarmKind::VeryLow, 3, 0, false, 3}, h).sound == 2); } CHECK(look_of({AlarmKind::NoData, 3, 0, false, 2}, h).sound > 0);
  TmpDir q; Settings s; s.widgets = default_layout(Therapy::Pens); s.alarms.phone_rings = true; CHECK(save_settings(q.p, s) && load_settings(q.p).alarms.phone_rings); }
TEST(care_minutes_under_70) { int64_t t = 1'790'000'000'000; auto m = [&](std::vector<std::pair<int, int>> v) { std::vector<Reading> h; for (auto [min, g] : v) h.push_back({t + min * 60'000ll, g, Trend::Flat}); return minutes_below(h, 70); }; CHECK(m({}) == 0); CHECK(m({{0, 100}, {5, 90}}) == 0); CHECK(m({{0, 80}, {5, 69}, {10, 65}, {15, 70}}) == 10); CHECK(m({{0, 60}, {120, 100}}) == 5); CHECK(m({{0, 100}, {5, 60}}) == 5); }  // o gaură de două ore nu devine două ore de hipoglicemie
TEST(care_very_high_mentions_ketones) { int64_t now = utc_now_ms(); Settings s; s.widgets = default_layout(Therapy::Pens); auto n = [&](AlarmKind k) { return card_text(now_at(now, 320, k), s, SoundResult::Playing, now).note; }; CHECK(n(AlarmKind::VeryHigh) == ro::kVeryHighTip); CHECK(n(AlarmKind::High) == ro::kHighTip); s.therapy = Therapy::None; CHECK(n(AlarmKind::VeryHigh) == ro::kHighTip); }
TEST(care_album) {
  wchar_t d[300]; if (!GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) SKIP(); int64_t now = utc_now_ms(); Canvas all(1960, 1640, 1, L"Segoe UI"); all.fill({0, 0, 1960, 1640}, 0, 0x3A4656FF); float y = 10; Settings s; s.widgets = default_layout(Therapy::Pens);
  auto put = [&](int g, const char* theme, int v, AlarmKind k, bool full, float x, float at) { s.low_carbs = g; s.theme = theme; auto n = now_at(now, v, k); auto t = card_text(n, s, SoundResult::Playing, now); auto z = full ? full_size(t) : alarm_size(t); Canvas c(int(z.w * 1.5f), int(z.h * 1.5f), 1.5f, L"Segoe UI Variable Display"); full ? draw_full(c, t, n, s, true) : draw_alarm(c, t, n, s); all.picture(c.pixels().data(), c.pw(), c.ph(), {x, at, z.w * 1.2f, z.h * 1.2f}); return z.h * 1.2f; };
  float a = put(0, "sticla", 66, AlarmKind::Low, false, 10, y); put(8, "copii", 64, AlarmKind::Low, false, 960, y); y += a + 14; put(0, "sticla", 320, AlarmKind::VeryHigh, false, 10, y); put(0, "copii", 65, AlarmKind::Low, false, 960, y); y += a + 14; put(15, "sticla", 51, AlarmKind::VeryLow, true, 10, y);
  CHECK(save_png(std::filesystem::path(d) / "corecturi.png", all.pixels(), 1960, 1640)); }
