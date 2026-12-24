// SPDX-License-Identifier: GPL-3.0-only
#include "app/phone_guide.h"
#include "core/format_ro.h"
#include "core/runtime.h"
#include "core/strings_ro.h"
#include <algorithm>
#include <format>
static uint32_t soft(const Theme& t) { return with_alpha(t.ink, .80f); }
static void words(Ui& u, const std::wstring& s, RectF r, float size = 13.5f, int weight = 500, uint32_t col = 0, Align v = Align::Left) { u.c.text(s, r, {size, col ? col : soft(u.t), weight, Align::Left, v, false, true}); }
static void box(Ui& u, RectF r, float rad = 14, bool on = false) { bool hot = u.hot(); u.c.fill(r, rad, on ? with_alpha(u.t.mark, .16f) : with_alpha(u.t.ink, hot ? .12f : .075f)); u.c.stroke(r, rad, on ? with_alpha(u.t.mark, .9f) : with_alpha(u.t.ink, .12f), on ? 1.8f : 1.f); }
static void number(Ui& u, Pt m, int n, bool on = true) { u.c.circle(m, 11, on ? u.t.pick : with_alpha(u.t.ink, .22f)); u.text(std::to_wstring(n), {m.x - 12, m.y - 11, 24, 22}, 12.5f, 800, on ? u.t.on_pick : u.t.ink, Align::Center); }
static float line(Ui& u, int n, const std::wstring& s, RectF r, float h) { number(u, {r.x + 12, r.y + 13}, n); words(u, s, {r.x + 34, r.y + 3, r.w - 34, h - 4}, h > 60 ? 13.f : 13.5f, 550, u.t.ink); return r.y + h; }
void PhoneGuide::go(Step s) { step_ = s; said_.clear(); big_.clear(); ok_ = false; if (d_.save) d_.save(); if (d_.refresh) d_.refresh(); }
void PhoneGuide::next() {
  if (!can_next()) return; if (step_ != Find) { go(Step(step_ + 1)); return; } if (!d_.find) return; busy_ = true; ok_ = false; said_.clear(); big_.clear(); d_.find(p_.address); d_.refresh();
}
void PhoneGuide::found(const PhoneFound& f) {
  busy_ = false; big_.clear(); auto& r = f.result; ok_ = !f.address.empty() && has_data(r.status); const int64_t now = r.server_ms ? r.server_ms : utc_now_ms();
  if (!ok_) said_ = r.status == FetchStatus::Denied ? ro::kPhoneBad : !f.address.empty() && r.status == FetchStatus::BadResponse ? ro::kPhoneOther : f.shut ? ro::kPhoneShut : !f.net ? ro::kPhoneNoNet : ro::kPhoneNone;
  else if (r.readings.empty()) said_ = ro::kPhoneEmpty; else { auto& v = r.readings.back(); auto min = std::max<int64_t>(0, (now - v.t_ms) / kMinute); big_ = format_value(v.mgdl, mmol_); said_ = min <= 15 ? std::wstring(ro::kSetWorks) + (min < 1 ? std::wstring(ro::kSetNow) : fill(ro::kAgo, std::format(L"{} min", min))) : std::wstring(ro::kSetOld); }
  if (ok_) { p_.on = true; p_.address = f.address; if (d_.save) d_.save(); } d_.refresh();
}
void PhoneGuide::seen(std::vector<BtPhone> v, bool radio) { near_ = std::move(v); bt_ = !radio ? Bt::NoRadio : Bt::List; d_.refresh(); }
void PhoneGuide::code(const std::wstring& c) { code_ = c; bt_ = Bt::Code; d_.refresh(); }
void PhoneGuide::paired(BtResult r, bool network) { bt_ = r == BtResult::NoRadio ? Bt::NoRadio : r != BtResult::Paired ? Bt::Failed : network ? Bt::Paired : Bt::NoTether; d_.refresh(); }
void PhoneGuide::build(Ui& u, RectF a) {
  const float w = (a.w - 24) / 4; for (int i = 0; i < 4; ++i) {  // pașii: cei făcuți se pot revedea cu o apăsare
    RectF r{a.x + float(i) * (w + 8), a.y, w, 32}; bool on = i == step_, past = i < step_ || (i == Find && p_.on); u.c.fill(r, 16, on ? with_alpha(u.t.mark, .24f) : with_alpha(u.t.ink, .07f)); if (on) u.c.stroke(r, 16, with_alpha(u.t.mark, .9f), 1.4f); number(u, {r.x + 18, r.y + 16}, i + 1, on || past); u.text(ro::kGuideStep[i], {r.x + 36, r.y, r.w - 42, 32}, 13.5f, on ? 700 : 550, on ? u.t.ink : soft(u.t));
    if (i != step_ && (i == App || p_.app >= 0)) u.area(r, ro::kGuideStep[i], [this, i] { go(Step(i)); }); }
  RectF b{a.x, a.y + 42, a.w, a.h - 42}; void (PhoneGuide::* page[])(Ui&, RectF) = {&PhoneGuide::app, &PhoneGuide::server, &PhoneGuide::road, &PhoneGuide::search}; (this->*page[step_])(u, b);
}
void PhoneGuide::app(Ui& u, RectF a) {
  u.text(ro::kGuideApp, {a.x, a.y, a.w, 26}, 16, 700); const float w = (a.w - 14) / 2, h = 104; for (int i = 0; i < 4; ++i) { RectF r{a.x + float(i % 2) * (w + 14), a.y + 36 + float(i / 2) * (h + 12), w, h}; box(u, r, 16, p_.app == i); u.c.glyph(0xE8EA, {r.x + 16, r.y + 14, 34, 34}, 24, p_.app == i ? u.t.mark : u.t.ink); u.text(std::wstring(ro::kPhoneApps[i]), {r.x + 58, r.y + 14, r.w - 70, 30}, 18, 750); words(u, ro::kGuideAppSub[i], {r.x + 58, r.y + 46, r.w - 74, 50}, 13); u.area(r, std::wstring(ro::kPhoneApps[i]), [this, i] { p_.app = i; go(Server); }); }
}
// Un telefon desenat, cu comutatoarele exact cum trebuie să rămână: vezi dintr-o privire ce e pornit și ce e oprit.
static void phone_screen(Ui& u, RectF r, int app) {
  struct Row { const wchar_t* n; bool on; }; static const struct { const wchar_t* head; Row row[3]; int n; } v[] = {{L"Inter-app settings", {{L"xDrip Web Service", true}, {L"Open Web Service", true}}, 2}, {L"Web server", {{L"Active", true}, {L"Local only", false}, {L"Use SSL", false}}, 3}, {L"Web server", {{L"Active", true}, {L"Local only", false}, {L"Use SSL", false}}, 3}, {L"Garmin and Fitbit", {{L"Local web server", true}, {L"Open web server", true}}, 2}}; auto& q = v[app];
  u.c.fill(r, 24, 0x05080DFF); u.c.stroke(r, 24, 0x5A6A7CFF, 2); u.c.fill({r.x + 8, r.y + 8, r.w - 16, r.h - 16}, 17, 0x1A222CFF); u.c.fill({r.x + r.w / 2 - 18, r.y + 13, 36, 5}, 2.5f, 0x05080DFF); u.c.text(q.head, {r.x + 20, r.y + 26, r.w - 40, 24}, {14.5f, 0xFFFFFFFF, 700});
  for (int i = 0; i < q.n; ++i) { RectF k{r.x + 16, r.y + 58 + float(i) * 48, r.w - 32, 42}; u.c.fill(k, 11, 0x28323EFF); TextStyle st{12.8f, 0xFFFFFFFF, 600}; while (st.size > 10 && u.c.measure(q.row[i].n, st) > k.w - 62) st.size -= .4f; u.c.text(q.row[i].n, {k.x + 12, k.y, k.w - 62, k.h}, st); RectF s{k.x + k.w - 46, k.y + 11, 36, 20}; bool on = q.row[i].on; u.c.fill(s, 10, on ? 0x36C98FFF : 0x596472FF); u.c.circle({on ? s.x + 26 : s.x + 10, s.y + 10}, 7.5f, 0xFFFFFFFF); }
}
void PhoneGuide::server(Ui& u, RectF a) {
  const int k = std::clamp(p_.app, 0, 3); const float w = a.w - 236; u.text(std::wstring(ro::kGuideServer) + std::wstring(ro::kPhoneApps[k]) + L":", {a.x, a.y, w, 26}, 16, 700); float y = a.y + 38; for (int i = 0; i < 4; ++i) y = line(u, i + 1, ro::kGuideServerSteps[k][i], {a.x, y, w - 14, 0}, 44);
  RectF n{a.x, a.y + 222, w - 14, 74}; box(u, n); words(u, ro::kGuideKeep, {n.x + 14, n.y + 9, n.w - 28, n.h - 14}, 12.6f); words(u, ro::kGuideLike, {a.x + a.w - 214, a.y + 2, 214, 22}, 12.8f, 600); phone_screen(u, {a.x + a.w - 214, a.y + 28, 206, 226}, k);
}
void PhoneGuide::road(Ui& u, RectF a) {
  u.text(ro::kGuideWay, {a.x, a.y, a.w, 26}, 16, 700); const float w = 206; for (int i = 0; i < 4; ++i) { RectF r{a.x, a.y + 34 + float(i) * 66, w, 58}; static const wchar_t g[] = {0xE702, 0xE701, 0xE88A, 0xE88E}; box(u, r, 14, road_ == i); u.c.glyph(g[i], {r.x + 10, r.y + 13, 32, 32}, 21, road_ == i ? u.t.mark : u.t.ink); u.text(ro::kWayName[i], {r.x + 48, r.y + 8, r.w - 54, 22}, 14.5f, 700); u.text(ro::kWaySub[i], {r.x + 48, r.y + 30, r.w - 52, 18}, 11.8f, 500, soft(u.t)); if (road_ != i) u.area(r, ro::kWayName[i], [this, i] { road_ = i; d_.refresh(); }); }
  RectF p{a.x + w + 14, a.y + 34, a.w - w - 14, 256}; box(u, p); RectF in{p.x + 16, p.y + 12, p.w - 32, p.h - 24}; if (road_ == 0) { bluetooth(u, in); return; }
  float y = in.y; for (int i = 0; i < 3; ++i) y = line(u, i + 1, ro::kWaySteps[road_][i], {in.x, y, in.w, 0}, 52); if (road_ == 2 && d_.open) u.button({in.x, in.y + 164, 170, 34}, ro::kOpenWifi, false, [this] { d_.open(OpenWifi); }); if (road_ > 1) words(u, ro::kWayData, {in.x, in.y + in.h - 34, in.w, 36}, 12);
}
void PhoneGuide::bluetooth(Ui& u, RectF a) {
  float y = line(u, 1, ro::kWaySteps[0][0], {a.x, a.y, a.w, 0}, 40); y = line(u, 2, ro::kWaySteps[0][1], {a.x, y, a.w, 0}, 40); RectF m{a.x + 34, y, a.w - 34, 60};  // locul în care vorbește împerecherea
  auto say = [&](const wchar_t* s, uint32_t col) { words(u, s, {m.x + 158, m.y - 2, m.w - 158, m.h}, 12.6f, 600, col, Align::Center); }; auto find = [&] { u.button({m.x, m.y + 12, 148, 34}, ro::kBtFind, bt_ != Bt::Paired, [this] { bt_ = Bt::Looking; near_.clear(); d_.look(); d_.refresh(); }); };
  switch (d_.look ? bt_ : Bt::Idle) {
    case Bt::Idle: if (d_.look) find(); break;
    case Bt::Looking: words(u, ro::kBtLooking, m, 13.5f, 600, u.t.ink, Align::Center); break;
    case Bt::List: if (near_.empty()) { find(); say(ro::kBtNone, u.t.high); break; } u.text(ro::kBtChoose, {m.x, m.y, m.w, 20}, 12.8f, 600); { float x = m.x, n = float(std::min<size_t>(near_.size(), 3)), w = (m.w - 8 * (n - 1)) / n; for (size_t i = 0; i < near_.size() && i < 3; ++i) { u.button({x, m.y + 22, std::min(w, 220.f), 32}, near_[i].name.substr(0, 26), i == 0, [this, at = near_[i].addr] { bt_ = Bt::Waiting; d_.pair(at); d_.refresh(); }); x += std::min(w, 220.f) + 8; } } break;
    case Bt::Waiting: words(u, ro::kBtWait, m, 13.5f, 600, u.t.ink, Align::Center); break;
    case Bt::Code: u.text(code_, {m.x, m.y + 6, 130, 44}, 30, 800, u.t.mark); words(u, ro::kBtSame, {m.x + 136, m.y, m.w - 136, 20}, 12.8f, 600, u.t.ink); u.button({m.x + 136, m.y + 22, 128, 32}, ro::kBtYes, true, [this] { bt_ = Bt::Waiting; d_.same(true); d_.refresh(); }); u.button({m.x + 272, m.y + 22, 60, 32}, ro::kBtNo, false, [this] { bt_ = Bt::Waiting; d_.same(false); d_.refresh(); }); break;
    case Bt::Paired: find(); say(ro::kBtPaired, u.t.ok); break; case Bt::NoTether: find(); say(ro::kBtTether, u.t.high); break; case Bt::NoRadio: find(); say(ro::kBtNoRadio, u.t.high); break; case Bt::Failed: find(); say(ro::kBtFail, u.t.high); break;
  }
  y = m.y + m.h + 2; line(u, 3, ro::kWaySteps[0][2], {a.x, y, a.w - 156, 0}, 62); if (d_.open) u.button({a.x + a.w - 144, y + 8, 144, 32}, ro::kBtOpen, bt_ == Bt::Paired, [this] { d_.open(OpenBluetooth); }); words(u, ro::kWayData, {a.x, a.y + a.h - 27, a.w, 32}, 11.4f);
}
void PhoneGuide::search(Ui& u, RectF a) {
  const float w = (a.w - 16) / 2; u.field({a.x, a.y, w, 62}, ro::kPhoneAddress, p_.address, false, ro::kPhoneAddressHint, [this](std::string v) { p_.address = phone_address(v); said_.clear(); big_.clear(); ok_ = false; d_.save(); d_.refresh(); });
  u.field({a.x + w + 16, a.y, w, 62}, ro::kPhoneKey, "", true, ro::kPhoneKeyHint, [this](std::string v) { while (!v.empty() && (unsigned char)v.back() <= ' ') v.pop_back(); if (d_.save_key) d_.save_key(v); said_.clear(); ok_ = false; d_.refresh(); }); u.on_enter([this] { next(); });
  RectF q{a.x, a.y + 78, a.w, 90}; if (busy_) u.text(ro::kTrying, {q.x, q.y, q.w, 40}, 15, 600, soft(u.t)); else if (!said_.empty()) { bool good = ok_ && !big_.empty(); uint32_t col = good ? u.t.ok : u.t.high; u.c.fill(q, 16, with_alpha(col, .13f)); u.c.stroke(q, 16, with_alpha(col, .8f), 1.2f); float x = q.x + 22; if (good) { TextStyle st{46, u.t.ok, 750}; float n = u.c.measure(big_, st); u.c.text(big_, {x, q.y, n + 8, q.h}, st); x += n + 24; } words(u, said_, {x, q.y, q.x + q.w - 20 - x, q.h}, 14.5f, 600, u.t.ink, Align::Center); }
  words(u, ro::kPhoneOwnNet, {a.x, a.y + 182, a.w, 22}, 12.8f); if (p_.on) u.button({a.x, a.y + 214, 220, 34}, ro::kPhoneOff, false, [this] { p_.on = false; said_.clear(); ok_ = false; d_.save(); go(App); });
}
