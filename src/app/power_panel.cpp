// SPDX-License-Identifier: GPL-3.0-only
#include "app/power_panel.h"
#include <algorithm>
#include "core/strings_ro.h"
std::vector<MenuRow> power_rows(std::function<void(Power)> f, bool note) {
  auto row = [&](const wchar_t* t, Power p, wchar_t g) { return MenuRow{t, [f, p] { if (f) f(p); }, g}; }; std::vector<MenuRow> r; if (note) r = {{ro::kPowerQuiet, nullptr}, {L"", nullptr, 0, false, true}};
  r.push_back(row(ro::kSleep, Power::Sleep, 0xE708)); r.push_back(row(ro::kRestart, Power::Restart, 0xE777)); r.push_back(row(ro::kShutdown, Power::Shutdown, 0xE7E8)); r.push_back({L"", nullptr, 0, false, true}); r.push_back(row(ro::kLockPc, Power::Lock, 0xE72E)); r.push_back(row(ro::kSignOut, Power::SignOut, 0xF3B1)); return r;
}
bool power_asks(Power p) { return p != Power::Lock && p != Power::Sleep; }
void build_power_ask(Ui& u, Power p, std::function<void()> yes, std::function<void()> no) {
  auto& t = u.t; auto& c = u.c; bool again = p == Power::Restart, out = p == Power::SignOut; c.circle({52, 54}, 26, with_alpha(t.mark, .2f)); c.glyph(again ? 0xE777 : out ? 0xF3B1 : 0xE7E8, {26, 28, 52, 52}, 23, t.mark);
  u.text(again ? ro::kAskRestart : out ? ro::kAskSignOut : ro::kAskShutdown, {94, 24, kPowerAskW - 116, 28}, 18, 750); u.text(ro::kPowerSave, {94, 53, kPowerAskW - 116, 22}, 13.5f, 500, with_alpha(t.ink, .9f));
  if (!out) u.text(ro::kPowerNoAlarm, {94, 80, kPowerAskW - 116, 58}, 13.5f, 600, with_alpha(t.ink, .9f), Align::Left, true);
  float w = (kPowerAskW - 60) / 2; u.button({24, kPowerAskH - 58, w, 38}, again ? ro::kSureRestart : out ? ro::kSureSignOut : ro::kSureShutdown, true, std::move(yes)); u.button({36 + w, kPowerAskH - 58, w, 38}, ro::kNo, false, std::move(no));
}
void build_leave(Ui& u, const LeaveView& v) {
  auto& t = u.t; auto& c = u.c; const float L = 26, W = kLeaveW - 52; auto soft = with_alpha(t.ink, .84f); u.text(ro::kLeaveQ, {L, 20, W, 30}, 21, 750); u.text(ro::kLeaveSub, {L, 50, W, 22}, 13.5f, 500, soft);
  auto card = [&](RectF r, wchar_t g, uint32_t col, const wchar_t* a, const wchar_t* b, std::function<void()> f, bool first) { c.fill(r, 16, first ? with_alpha(t.mark, u.hot() ? .26f : .16f) : with_alpha(t.ink, u.hot() ? .14f : .08f)); c.stroke(r, 16, first ? with_alpha(t.mark, .85f) : with_alpha(t.ink, .16f), first ? 1.8f : 1); c.glyph(g, {r.x + 14, r.y + 12, 34, 34}, 22, col); u.text(a, {r.x + 58, r.y + 12, r.w - 74, 26}, 16, 700); c.text(b, {r.x + 58, r.y + 40, r.w - 76, r.h - 46}, {13, soft, 500, Align::Left, Align::Left, false, true}); u.area(r, a, std::move(f)); };
  card({L, 84, W, 112}, 0xEA8F, t.mark, ro::kLeaveStay, ro::kLeaveStayHow, v.stay, true); card({L, 206, W, 74}, 0xE7E8, t.ink, ro::kLeaveStop, ro::kLeaveStopHow, v.stop, false);
  if (v.set_autostart) u.toggle({L + 4, 288, W - 8, 34}, ro::kAutostartAsk, v.autostart, v.set_autostart, ro::kAutostart); u.button({L + W - 130, kLeaveH - 56, 130, 36}, ro::kCancel, false, v.cancel);
}
static float words_height(const AskBox& a, const Theme& t) { Canvas c(8, 8, 1, t.font); const float W = kQuestionW - 118; int lines = 0; float x = 0, gap = c.measure(L" ", {13.5f, t.ink, 500}); auto s = a.text + L"\n"; std::wstring word; for (wchar_t k : s) { if (k != L' ' && k != L'\n') { word += k; continue; } float w = c.measure(word, {13.5f, t.ink, 500}); if (x > 0 && x + w > W) { ++lines; x = 0; } x += w + gap; word.clear(); if (k == L'\n') { ++lines; x = 0; } } return float(std::max(1, lines)) * 19 + 6; }
float ask_height(const AskBox& a, const Theme& t) { return std::clamp(58 + words_height(a, t) + 74, 168.f, 420.f); }
void build_ask(Ui& u, const AskBox& a) {
  auto& t = u.t; auto& c = u.c; float H = c.h(); uint32_t col = a.warn ? t.high : t.mark; c.circle({52, 54}, 26, with_alpha(col, .2f)); c.glyph(a.warn ? 0xE7BA : a.no.empty() ? 0xE946 : 0xE9CE, {26, 28, 52, 52}, 23, col); u.text(a.title, {94, 24, kQuestionW - 116, 28}, 18, 750); u.text(a.text, {94, 56, kQuestionW - 116, H - 126}, 13.5f, 500, with_alpha(t.ink, .92f), Align::Left, true);
  float w = (kQuestionW - 60) / 2; if (a.no.empty()) { u.button({36 + w, H - 58, w, 38}, a.yes, true, a.shut); return; } u.button({24, H - 58, w, 38}, a.yes, true, a.go); u.button({36 + w, H - 58, w, 38}, a.no, false, a.shut); }
