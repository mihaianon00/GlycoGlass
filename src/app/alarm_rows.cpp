// SPDX-License-Identifier: GPL-3.0-only
#include "app/alarm_rows.h"
#include "app/first_run.h"
#include "core/strings_ro.h"
#include <algorithm>
using enum AlarmKind;
static AlarmRule& at(AlarmConfig& a, AlarmKind k) { return *const_cast<AlarmRule*>(rule_for(a, k)); }
bool step_threshold(AlarmConfig& a, AlarmKind k, int dir) {
  struct Lim { int lo, hi, step; } l = k == VeryLow ? Lim{40, 100, 5} : k == Low ? Lim{50, 130, 5} : k == High ? Lim{120, 400, 10} : k == VeryHigh ? Lim{150, 500, 10} : k == NoData ? Lim{15, 60, 5} : Lim{1, 10, 1};
  auto c = a; auto& r = at(c, k); r.threshold += dir * l.step; if (r.threshold < l.lo || r.threshold > l.hi || !thresholds_ok(c)) return false; a = c; return true;
}
void alarm_rows(Ui& u, RectF a, const Settings& s, bool full, std::function<void(std::function<void(Settings&)>)> change) {
  struct Row { AlarmKind k; const wchar_t* name; } rows[] = {{VeryLow, ro::kVeryLow}, {Low, ro::kLow}, {FallingFast, ro::kFalling}, {RisingFast, ro::kRiseFast}, {High, ro::kHigh}, {VeryHigh, ro::kVeryHigh}, {NoData, ro::kNoData}};
  constexpr int kRows = int(std::size(rows)); float h = a.h / kRows;
  for (int i = 0; i < kRows; ++i) {
    auto k = rows[i].k; std::wstring n = rows[i].name; auto& r = *rule_for(s.alarms, k); float y = a.y + i * h, line = full ? 32.f : h - 8;
    u.toggle({a.x, y + 2, 236, line}, n, r.on, [=](bool v) { change([=](Settings& x) { at(x.alarms, k).on = v; }); });
    std::wstring shown = k == NoData ? std::to_wstring(r.threshold) + ro::kMin : k == FallingFast || k == RisingFast ? format_value(r.threshold, false) + L" / min" : format_value(r.threshold, s.mmol);
    float x = a.x + 262, bw = 34; auto step = [&](const wchar_t* sign, float bx, int d) { auto c = s.alarms; bool ok = step_threshold(c, k, d); u.button({bx, y + 2 + (line - 30) / 2, bw, 30}, sign, false, ok ? std::function<void()>([=] { change([=](Settings& q) { step_threshold(q.alarms, k, d); }); }) : nullptr); if (ok) u.hots.back().name = n + L" " + sign; };
    step(L"−", x, -1); u.text(shown, {x + bw, y + 2, 84, line}, 15, 700, r.on ? 0 : with_alpha(u.t.ink, .5f), Align::Center); step(L"+", x + bw + 84, 1);
    if (full) {
      float y2 = y + 35; u.toggle({a.x + 16, y2, 128, 26}, ro::kSoundWord, r.sound, [=](bool v) { change([=](Settings& q) { at(q.alarms, k).sound = v; }); }, n + L" sunet");
      int cap = k == VeryLow ? 15 : k == Low || k == FallingFast ? 60 : k == NoData || k == RisingFast ? 120 : 240; auto sn = [&](const wchar_t* sign, float bx, int d) { int v = r.snooze_min + d; bool ok = v >= 5 && v <= cap; u.button({bx, y2, 28, 26}, sign, false, ok ? std::function<void()>([=] { change([=](Settings& q) { at(q.alarms, k).snooze_min = v; }); }) : nullptr); if (ok) u.hots.back().name = n + L" amânare " + sign; };
      u.text(ro::kSnoozeWord, {a.x + 180, y2, 84, 26}, 14, 500, with_alpha(u.t.ink, .8f)); sn(L"−", x + 6, -5); u.text(std::to_wstring(r.snooze_min) + ro::kMin, {x + 34, y2, 84, 26}, 14, 600, 0, Align::Center); sn(L"+", x + bw + 84, 5);
      if (i < kRows - 1) u.c.line({a.x, y + h - 2}, {a.x + a.w, y + h - 2}, with_alpha(u.t.ink, .14f), 1);
    }
  }
}
