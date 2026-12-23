// SPDX-License-Identifier: GPL-3.0-only
#include "app/power_panel.h"
#include "core/strings_ro.h"
std::vector<MenuRow> power_rows(std::function<void(Power)> f, bool note) {
  auto row = [&](const wchar_t* t, Power p, wchar_t g) { return MenuRow{t, [f, p] { if (f) f(p); }, g}; }; std::vector<MenuRow> r; if (note) r = {{ro::kPowerQuiet, nullptr}, {L"", nullptr, 0, false, true}};
  r.push_back(row(ro::kSleep, Power::Sleep, 0xE708)); r.push_back(row(ro::kRestart, Power::Restart, 0xE777)); r.push_back(row(ro::kShutdown, Power::Shutdown, 0xE7E8)); r.push_back({L"", nullptr, 0, false, true}); r.push_back(row(ro::kLockPc, Power::Lock, 0xE72E)); r.push_back(row(ro::kSignOut, Power::SignOut, 0xF3B1)); return r;
}
bool power_asks(Power p) { return p != Power::Lock && p != Power::Sleep; }
void build_power_ask(Ui& u, Power p, std::function<void()> yes, std::function<void()> no) {
  auto& t = u.t; auto& c = u.c; bool again = p == Power::Restart, out = p == Power::SignOut; c.circle({52, 54}, 26, with_alpha(t.ok, .2f)); c.glyph(again ? 0xE777 : out ? 0xF3B1 : 0xE7E8, {26, 28, 52, 52}, 23, t.ok);
  u.text(again ? ro::kAskRestart : out ? ro::kAskSignOut : ro::kAskShutdown, {94, 24, kPowerAskW - 116, 28}, 18, 750); u.text(ro::kPowerSave, {94, 53, kPowerAskW - 116, 22}, 13.5f, 500, with_alpha(t.ink, .9f));
  if (!out) u.text(ro::kPowerNoAlarm, {94, 80, kPowerAskW - 116, 58}, 13.5f, 600, with_alpha(t.ink, .9f), Align::Left, true);
  float w = (kPowerAskW - 60) / 2; u.button({24, kPowerAskH - 58, w, 38}, again ? ro::kSureRestart : out ? ro::kSureSignOut : ro::kSureShutdown, true, std::move(yes)); u.button({36 + w, kPowerAskH - 58, w, 38}, ro::kNo, false, std::move(no));
}
