// SPDX-License-Identifier: GPL-3.0-only
#include "app/first_run.h"
#include "app/alarm_rows.h"
#include "app/pieces.h"
#include "app/play_pieces.h"
#include "app/sign.h"
#include "app/theme_view.h"
#include "core/help_note.h"
#include "core/runtime.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include "guard/nightscout.h"
#include "guard/phone.h"
#include "ui/palette.h"
#include <format>
bool thresholds_ok(const AlarmConfig& a) { return a.very_low.threshold < a.low.threshold && a.low.threshold < a.high.threshold && a.high.threshold < a.very_high.threshold; }
std::wstring fetch_text(const FetchResult& r, bool mmol) {
  switch (r.status) {
    case FetchStatus::Offline: return ro::kOffline; case FetchStatus::Denied: case FetchStatus::SecretRejected: return ro::kDenied; case FetchStatus::BadResponse: return ro::kBad;
    default: return r.readings.empty() ? std::wstring(ro::kWorksEmpty) + ro::kNever : ro::kWorks + format_value(r.readings.back().mgdl, mmol) + L" " + (mmol ? L"mmol/L" : L"mg/dL");
  }
}
Pasted read_address(const std::string& in) {
  std::string s = in; for (auto h : {"https://", "http://", "HTTPS://", "HTTP://", "Https://", "Http://"}) if (auto p = s.find(h); p != s.npos) { s.erase(0, p); break; }
  while (!s.empty() && (unsigned char)s.front() <= ' ') s.erase(0, 1); s = s.substr(0, s.find_first_of(" \t\r\n\"'<>,;")); Pasted o; for (auto t : {"?token=", "&token="}) if (auto k = s.find(t); k != s.npos) o.key = s.substr(k + 7, s.find_first_of("&#", k + 7) - (k + 7));
  o.url = normalize_url(s); auto slash = o.url.find('/', o.url.starts_with("https://") ? 8 : 7); if (slash != o.url.npos) for (auto t : {"/api", "/report", "/admin", "/profile", "/food", "/clock", "/bgnow", "/split", "/index"}) if (auto p = o.url.find(t, slash); p != o.url.npos) { o.url.resize(p); break; }  // paginile Nightscout-ului, copiate din browser
  while (!o.url.empty() && o.url.back() == '.') o.url.pop_back(); return o;
}
static uint32_t soft(const Theme& t) { return with_alpha(t.ink, .78f); }
static void para(Ui& u, const std::wstring& s, RectF r, float size = 13.5f, Align h = Align::Left, int weight = 500, uint32_t col = 0) { u.c.text(s, r, {size, col ? col : soft(u.t), weight, h, Align::Left, false, true}); }
static void box(Ui& u, RectF r, float rad = 14) { u.c.fill(r, rad, with_alpha(u.t.ink, .075f)); u.c.stroke(r, rad, with_alpha(u.t.ink, .10f), 1); }
static void card(Ui& u, RectF r, bool on) { bool hot = u.hot(); u.c.fill(r, 18, on ? with_alpha(u.t.mark, .14f) : with_alpha(u.t.ink, hot ? .12f : .075f)); u.c.stroke(r, 18, on ? u.t.mark : with_alpha(u.t.ink, .14f), on ? 2.f : 1.f); if (!on) return; Pt m{r.x + r.w - 24, r.y + 24}; u.c.circle(m, 10, u.t.pick); Pt p[] = {{m.x - 4.5f, m.y}, {m.x - 1, m.y + 3.5f}, {m.x + 4.8f, m.y - 3.6f}}; u.c.path(p, u.t.on_pick, 1.9f); }
void FirstRun::tested(const FetchResult& r) {
  busy_ = false; big_.clear(); result_ok_ = has_data(r.status) && r.status != FetchStatus::SecretRejected; const int64_t here = laptop_now_ms(), now = r.server_ms ? r.server_ms : utc_now_ms(); const bool wrong = r.server_ms && std::llabs(r.server_ms - here) > 2 * kMinute + 30'000;
  if (r.status == FetchStatus::Offline) result_ = ro::kSetOffline; else if (r.status == FetchStatus::Denied) { want_key_ = true; result_ = d_.has_key() ? ro::kSetBadKey : ro::kSetNeedKey; } else if (r.status == FetchStatus::SecretRejected) { want_key_ = true; result_ = ro::kSetBadKey; } else if (r.status == FetchStatus::BadResponse) result_ = ro::kSetBadPage;
  else if (r.readings.empty()) result_ = ro::kSetEmpty; else { auto& v = r.readings.back(); auto min = std::max<int64_t>(0, (now - v.t_ms) / 60'000); big_ = format_value(v.mgdl, s_.mmol); result_ = min <= 15 ? std::format(L"{}{}", ro::kSetWorks, min < 1 ? std::wstring(ro::kSetNow) : fill(ro::kAgo, std::format(L"{} min", min))) : std::wstring(ro::kSetOld); }
  if (wrong && result_ok_) result_ += ro::kSetClock; if (result_ok_) d_.save(s_); d_.refresh();
}
bool FirstRun::can_continue() const { return step_ == Source ? by_phone_ ? guide_.can_next() || guide_.ok() : !busy_ && !s_.ns_url.empty() : step_ == Terms ? accepted_ : step_ == Alarms ? thresholds_ok(s_.alarms) : true; }
void FirstRun::go(int n) { if (step_ == Terms && n > Terms) s_.terms = ro::kTerms; step_ = s_.setup_step = n; result_.clear(); big_.clear(); result_ok_ = false; own_values_ = false; d_.save(s_); }
void FirstRun::finish() { if (step_ == Terms) s_.terms = ro::kTerms; if (step_ == Ready) s_.news.asked = true; s_.setup_done = true; s_.setup_step = 0; d_.save(s_); d_.done(s_); }
void FirstRun::address(const std::string& v) { auto p = read_address(v); s_.ns_url = p.url; if (!p.key.empty()) d_.save_key(p.key); result_.clear(); big_.clear(); result_ok_ = false; }
void FirstRun::tryout() { if (busy_ || s_.ns_url.empty()) return; busy_ = true; result_.clear(); big_.clear(); d_.test(s_.ns_url); d_.refresh(); }
void FirstRun::hello(Ui& u) {
  if (d_.language) language_switch(u, {kFirstW - 32 - 180, 28, 180, 32}, [this](bool en) { d_.save(s_); d_.language(en); });
  struct { wchar_t g; uint32_t c; const wchar_t *a, *b; } v[] = {{0xE9D9, u.t.ok, ro::kHello1, ro::kHello1How}, {0xEA8F, 0xF5B13DFF, ro::kHello2, ro::kHello2How}, {0, 0xEF5148FF, ro::kHello3, ro::kHello3How}}; float y = 212; for (auto& q : v) { Pt m{210, y + 26}; if (q.g) u.c.glyph(q.g, {m.x - 26, m.y - 26, 52, 52}, 32, q.c); else hand_sign(u.c, m, 1.75f, q.c); u.text(q.a, {262, y, 470, 24}, 16, 700); para(u, q.b, {262, y + 25, 470, 44}); y += 100; }
}
void FirstRun::terms(Ui& u) {
  for (int i = 0; i < 6; ++i) { RectF r{40 + float(i % 2) * 416, 182 + float(i / 2) * 112, 404, 104}; box(u, r); Pt m{r.x + 27, r.y + 25}; u.c.circle(m, 12.5f, with_alpha(u.t.high, .95f)); u.text(std::to_wstring(i + 1), {m.x - 14, m.y - 12, 28, 24}, 14, 800, 0x14202FFF, Align::Center); u.text(std::wstring(ro::kTermsHead[i]), {r.x + 50, r.y + 12, r.w - 62, 26}, 15, 700); para(u, std::wstring(ro::kTermsText[i]), {r.x + 50, r.y + 39, r.w - 64, 62}, 12.8f); }
  RectF q{40, 520, 820, 38}; u.c.fill(q, 12, with_alpha(accepted_ ? u.t.mark : u.t.high, .13f)); u.c.stroke(q, 12, accepted_ ? with_alpha(u.t.mark, .8f) : u.t.high, 1.4f); u.toggle({q.x + 18, q.y + 2, q.w - 36, 34}, ro::kTermsAgree, accepted_, [this](bool v) { accepted_ = v; d_.refresh(); });
}
static void draw_way(Canvas& c, const Theme& t, Therapy w0, Pt o) {  // stilou, pompă, pastilă
  constexpr float k = .82f; auto X = [&](float x) { return o.x + x * k; }; auto Y = [&](float y) { return o.y + y * k; }; auto f = [&](float x, float y, float w, float h, float r, uint32_t q) { c.fill({X(x), Y(y), w * k, h * k}, r * k, q); }; uint32_t a = 0x4FA8FFFF, w = t.bright ? 0x8FA3B8FF : 0xF4F8FCFF, d = 0x33475EFF;
  if (w0 == Therapy::Pens) { f(-92, -15, 118, 30, 13, a); f(20, -13, 44, 26, 5, w); f(60, -7, 16, 14, 3, d); c.line({X(76), Y(0)}, {X(98), Y(0)}, w, 2.4f); f(-104, -9, 14, 18, 4, d); f(-40, -8, 40, 16, 4, w); }
  else if (w0 == Therapy::Pump) { f(-62, -38, 96, 76, 17, a); f(-50, -26, 56, 40, 7, d); Pt g[] = {{X(-42), Y(-2)}, {X(-28), Y(-12)}, {X(-4), Y(-6)}}; c.path(g, w, 2.4f); c.circle({X(20), Y(-6)}, 6, w); Pt p[] = {{X(34), Y(14)}, {X(62), Y(14)}, {X(70), Y(-6)}, {X(88), Y(-6)}}; c.path(p, w, 3); c.circle({X(94), Y(-6)}, 8, w); }
  else { f(-72, -21, 92, 42, 21, w); f(-26, -21, 46, 42, 21, a); f(-26, -21, 24, 42, 0, a); c.circle({X(62), Y(4)}, 19, w); c.line({X(48), Y(4)}, {X(76), Y(4)}, d, 2.4f); }
}
void FirstRun::insulin(Ui& u) {
  struct { Therapy t; const wchar_t *n, *how; } v[] = {{Therapy::Pens, ro::kPens, ro::kPensHow}, {Therapy::Pump, ro::kPump, ro::kPumpHow}, {Therapy::None, ro::kNoInsulin, ro::kNoInsulinHow}};
  for (int i = 0; i < 3; ++i) { RectF r{55 + float(i) * 270, 216, 250, 230}; card(u, r, s_.therapy == v[i].t); draw_way(u.c, u.t, v[i].t, {r.x + r.w / 2, r.y + 78}); u.text(v[i].n, {r.x, r.y + 132, r.w, 28}, 18, 700, 0, Align::Center); para(u, v[i].how, {r.x + 22, r.y + 162, r.w - 44, 56}, 13.5f, Align::Center); u.area(r, v[i].n, [this, t = v[i].t] { if (s_.therapy != t) { s_.therapy = t; if (!s_.setup_done) s_.widgets = default_layout(t); } d_.refresh(); }); }
}
void FirstRun::answer(Ui& u, RectF q) { bool good = result_ok_ && !big_.empty(); u.c.fill(q, 16, with_alpha(good ? u.t.ok : u.t.high, .13f)); u.c.stroke(q, 16, with_alpha(good ? u.t.ok : u.t.high, .8f), 1.2f); float x = q.x + 22; if (good) { TextStyle st{46, u.t.ok, 750}; float w = u.c.measure(big_, st); u.c.text(big_, {x, q.y, w + 8, q.h}, st); x += w + 24; } u.c.text(result_, {x, q.y, q.x + q.w - 20 - x, q.h}, {14.5f, u.t.ink, 600, Align::Left, Align::Center, false, true}); }
void FirstRun::source(Ui& u) {
  if (d_.phone.find) { for (int i = 0; i < 2; ++i) u.choice({150 + float(i) * 304, 182, 296, 34}, i ? ro::kTabPhone : L"Nightscout", by_phone_ == (i == 1), [this, i] { if (by_phone_ == (i == 1)) return; by_phone_ = i == 1; busy_ = false; result_.clear(); big_.clear(); result_ok_ = false; d_.refresh(); }); if (by_phone_) { guide_.build(u, {100, 224, 700, 338}); return; } }
  const float L = 150, W = 600, T = d_.phone.find ? 226.f : 196.f; u.field({L, T, W - 122, 66}, ro::kAddress, s_.ns_url, false, ro::kAddressHint, [this](std::string v) { address(v); tryout(); }); u.on_enter([this] { tryout(); }); u.button({L + W - 110, T + 26, 110, 40}, ro::kPaste, false, busy_ || !d_.paste ? nullptr : std::function<void()>([this] { auto t = d_.paste(); if (t.empty()) { result_ = ro::kPasteNone; d_.refresh(); return; } address(t); tryout(); }));
  float y = T + 78; if (want_key_ || d_.has_key()) { u.field({L, y, W, 66}, ro::kKey, "", true, d_.has_key() ? ro::kKeySaved : ro::kSetKeyHint, [this](std::string v) { while (!v.empty() && (unsigned char)v.back() <= ' ') v.pop_back(); d_.save_key(v); result_.clear(); tryout(); }); y += 72; } else { u.button({L, y, 130, 30}, ro::kHaveKey, false, [this] { want_key_ = true; d_.refresh(); }); y += 40; }
  if (busy_) u.text(ro::kTrying, {L, y, W, 30}, 15, 600, soft(u.t)); else if (!result_.empty()) answer(u, {L, y, W, 74});
  RectF n{L, 462, W, 94}; box(u, n); u.text(ro::kNoSource, {n.x + 18, n.y + 10, 300, 22}, 14, 700); bool ask = d_.ask_group && !s_.groups.empty(); para(u, ro::kNoSourceHow, {n.x + 18, n.y + 33, n.w - 36 - (ask ? 168.f : 0.f), 58}, 13); if (ask) u.button({n.x + n.w - 166, n.y + 31, 148, 34}, ro::kAskGroup, false, [this] { d_.ask_group(); });
}
void FirstRun::numbers(Ui& u) {
  for (int i = 0; i < 2; ++i) { RectF r{150 + float(i) * 310, 204, 290, 104}; card(u, r, s_.mmol == (i == 1)); u.text(i ? T(L"6,7", L"6.7") : L"120", {r.x + 22, r.y, 110, r.h}, 44, 750, u.t.ok); u.text(i ? L"mmol/L" : L"mg/dL", {r.x + 130, r.y + 26, 130, 26}, 17, 700); u.text(i ? ro::kUnitAbroad : ro::kUnitHome, {r.x + 130, r.y + 52, 150, 24}, 13, 500, soft(u.t)); u.area(r, i ? L"mmol/L" : L"mg/dL", [this, i] { s_.mmol = i == 1; d_.refresh(); }); }
  RectF q{150, 334, 600, 158}; box(u, q); u.text(ro::kTargetAsk + format_value(s_.target_lo, s_.mmol) + ro::kAnd + format_value(s_.target_hi, s_.mmol), {q.x + 20, q.y + 14, 560, 24}, 16, 700); u.slider({q.x + 20, q.y + 52, 265, 46}, ro::kTargetLow, format_value(s_.target_lo, s_.mmol), s_.target_lo, 60, 110, 1, [this](double v, bool) { s_.target_lo = int(v); }); u.slider({q.x + 315, q.y + 52, 265, 46}, ro::kTargetHigh, format_value(s_.target_hi, s_.mmol), s_.target_hi, 130, 250, 1, [this](double v, bool) { s_.target_hi = int(v); }); u.text(ro::kTargetHelp, {q.x + 20, q.y + 116, 560, 24}, 13, 500, soft(u.t));
}
void FirstRun::alarms(Ui& u) {
  if (own_values_) alarm_rows(u, {55, 200, 430, 270}, s_, false, [this](std::function<void(Settings&)> f) { f(s_); });
  else { using enum AlarmKind; struct { AlarmKind k; const wchar_t *n, *say; } v[] = {{VeryLow, ro::kVeryLow, ro::kSayVeryLow}, {Low, ro::kLow, ro::kSayLow}, {High, ro::kHigh, ro::kSayHigh}, {VeryHigh, ro::kVeryHigh, ro::kSayVeryHigh}, {NoData, ro::kNoData, ro::kSayNoData}}; RectF b{55, 200, 430, 240}; box(u, b); float y = b.y; for (auto& q : v) { auto& a = *rule_for(s_.alarms, q.k); if (y > b.y) u.c.line({b.x + 18, y}, {b.x + b.w - 18, y}, with_alpha(u.t.ink, .10f), 1); auto say = std::wstring(q.say); auto at = say.find(L'#'); say.replace(at, 1, q.k == NoData ? std::to_wstring(a.threshold) : format_value(a.threshold, s_.mmol)); u.toggle({b.x + 18, y + 1, b.w - 36, 46}, say, a.on, [this, k = q.k](bool on) { const_cast<AlarmRule*>(rule_for(s_.alarms, k))->on = on; d_.refresh(); }, q.n); y += 48; } }
  u.button({55, 484, 170, 34}, own_values_ ? ro::kSimpleView : ro::kOwnValues, false, [this] { own_values_ = !own_values_; d_.refresh(); });
  RectF n{505, 200, 340, 122}; u.c.fill(n, 14, with_alpha(u.t.high, .12f)); u.c.stroke(n, 14, with_alpha(u.t.high, .8f), 1.4f); para(u, ro::kNotDevice, {n.x + 18, n.y + 14, n.w - 36, 124}, 14, Align::Left, 600, u.t.ink);
  u.slider({505, 406, 340, 46}, ro::kVolume, std::to_wstring(int(s_.alarms.volume * 100 + .5f)) + L"%", s_.alarms.volume * 100, 10, 100, 5, [this](double v, bool) { s_.alarms.volume = float(v / 100); }); u.button({505, 484, 170, 34}, ro::kListenHow, false, [this] { d_.listen(s_.alarms.volume); });
}
void FirstRun::person(Ui& u) {
  auto& h = s_.help; const float L = 150, W = 600; auto put = [&](RectF r, const wchar_t* n, std::string HelpSettings::* f, const wchar_t* hint) { u.field(r, n, h.*f, false, hint, [this, f](std::string v) { s_.help.*f = v.substr(0, 100); d_.refresh(); }); }; put({L, 200, W, 66}, ro::kYourName, &HelpSettings::person, ro::kSetPersonHint); put({L, 280, 292, 66}, ro::kHelperName, &HelpSettings::contact, ro::kHelperHint); put({L + 308, 280, 292, 66}, ro::kHelperPhone, &HelpSettings::phone, ro::kPhoneHint);
  if (!h.phone.empty() && phone_digits(h.phone).empty()) u.text(ro::kPhoneOdd, {L, 350, W, 24}, 13, 600, u.t.high);
  RectF n{L, 384, W, 152}; box(u, n); RectF b{n.x + 20, n.y + 20, 128, 36}; u.c.fill(b, 18, 0xDB3A33FF); hand_sign(u.c, {b.x + 28, b.y + 18}, .8f, 0xFFFFFFFF); u.text(ro::kHelpWord, {b.x + 45, b.y, b.w - 50, b.h}, 14, 800, 0xFFFFFFFF); para(u, ro::kHelpWhat, {n.x + 168, n.y + 16, n.w - 188, 128});
}
void FirstRun::looks(Ui& u) {
  pics_.wear(s_); theme_cards(u, {55, 188, 790, 0}, s_.theme, pics_, [this](const std::string& id) { pick_theme(s_, id, today()); wear_colors(s_); d_.refresh(); }, nullptr); color_chips(u, {150, 464, 600, 40}, colors_of(s_), [this](const std::string& c, bool) { set_colors(s_, c); wear_colors(s_); d_.refresh(); });
}
void FirstRun::ready(Ui& u) {
  struct { const wchar_t *a, *b; } v[] = {{ro::kReady1, ro::kReady1How}, {ro::kReady2, ro::kReady2How}, {ro::kReady3, ro::kReady3How}}; for (int i = 0; i < 3; ++i) { RectF r{55 + float(i) * 270, 190, 250, 178}; box(u, r, 18); Pt m{r.x + r.w / 2, r.y + 44}; if (i == 0) { u.c.ring(m, 30, u.t.ok, 5); u.text(L"104", {m.x - 40, m.y - 17, 80, 34}, 20, 750, u.t.ok, Align::Center); } else if (i == 1) { u.c.circle(m, 30, 0xDB3A33FF); hand_sign(u.c, m, 1.45f, 0xFFFFFFFF); } else { static const wchar_t* keys[] = {L"Ctrl", L"Alt", L"B"}; float w[] = {52, 46, 38}, x = m.x - 76; for (int k = 0; k < 3; ++k) { RectF q{x, m.y - 17, w[k], 34}; u.c.fill(q, 8, with_alpha(u.t.ink, .14f)); u.c.stroke(q, 8, with_alpha(u.t.ink, .22f), 1); u.text(keys[k], q, 14, 650, 0, Align::Center); x += w[k] + 8; } }
    u.text(v[i].a, {r.x + 10, r.y + 86, r.w - 20, 24}, 15.5f, 700, 0, Align::Center); para(u, v[i].b, {r.x + 18, r.y + 112, r.w - 36, 62}, 13, Align::Center); }
  if (d_.autostart && d_.set_autostart) { box(u, {55, 380, 790, 62}); u.toggle({73, 381, 754, 36}, ro::kAutostartAsk, d_.autostart(), [this](bool v) { d_.set_autostart(v); d_.refresh(); }, ro::kAutostart); u.text(ro::kAutostartHow, {73, 414, 690, 22}, 12.5f, 500, soft(u.t)); }
  box(u, {55, 450, 790, 62}); u.toggle({73, 451, 754, 36}, ro::kNewsOn, s_.news.on, [this](bool v) { s_.news = {v, true, 0}; d_.refresh(); }); u.text(ro::kNewsShort, {73, 484, 690, 22}, 12.5f, 500, soft(u.t)); para(u, ro::kDeskSwapHow, {55, 520, 790, 44}, 13);
}
void FirstRun::build(Ui& u) {
  struct { const wchar_t *a, *b; wchar_t g; uint32_t c; } head[] = {{ro::kHelloQ, ro::kHelloSub, 0, 0x16B8A0FF}, {ro::kTermsQ, ro::kTermsSub, 0xE7BA, 0xD9822BFF}, {ro::kHow, ro::kHowSub, 0xE95E, 0x3B8BF0FF}, {ro::kSource, by_phone_ ? ro::kSourcePhoneSub : ro::kSourceSub, by_phone_ ? wchar_t(0xE8EA) : wchar_t(0xE774), 0x2FA36BFF}, {ro::kNumbersQ, ro::kNumbersSub, 0xE9D9, 0x16A5B8FF}, {ro::kAlarmsQ, ro::kAlarmsSub, 0xEA8F, 0xE0912AFF}, {ro::kPersonQ, ro::kPersonSub, 0xE77B, 0x8A63E0FF}, {ro::kThemeQ, ro::kThemeSub, 0xE790, 0xD65A9BFF}, {ro::kReadyQ, ro::kReadySub, 0xE73E, 0x2FA36BFF}};
  auto& q = head[step_]; RectF tile{kFirstW / 2 - 28, 26, 56, 56}; if (!q.g) draw_logo(u.c, tile); else { u.c.fill(tile, 14, q.c); u.c.fill({tile.x, tile.y, tile.w, tile.h / 2}, 14, 0xFFFFFF1C); u.c.stroke(tile, 14, 0xFFFFFF38, 1); u.c.glyph(q.g, tile, 28, 0xFFFFFFFF); }
  u.text(q.a, {40, 92, kFirstW - 80, 36}, 25, 700, 0, Align::Center); para(u, q.b, {140, 130, kFirstW - 280, 46}, 14.5f, Align::Center);
  void (FirstRun::* page[])(Ui&) = {&FirstRun::hello, &FirstRun::terms, &FirstRun::insulin, &FirstRun::source, &FirstRun::numbers, &FirstRun::alarms, &FirstRun::person, &FirstRun::looks, &FirstRun::ready}; (this->*page[step_])(u);
  const float y = 584; u.c.line({0, 566}, {kFirstW, 566}, with_alpha(u.t.ink, .12f), 1); if (!one_) { for (int i = 0; i < kPages; ++i) u.c.circle({kFirstW / 2 + (float(i) - (kPages - 1) / 2.f) * 16, y + 18}, i == step_ ? 4.6f : 3.4f, i == step_ ? u.t.mark : with_alpha(u.t.ink, i < step_ ? .60f : .24f)); if (step_ > 0) u.button({32, y, 120, 36}, ro::kBackStep, false, [this] { go(step_ - 1); d_.refresh(); }); }
  bool last = one_ || step_ == Ready, trying = step_ == Source && !(by_phone_ ? guide_.ok() : result_ok_); auto on = [this, last] { if (last) finish(); else { go(step_ + 1); d_.refresh(); } }; if (trying) u.button({kFirstW - 32 - 140 - 132, y, 120, 36}, ro::kLater, false, on);
  u.button({kFirstW - 32 - 140, y, 140, 36}, trying ? by_phone_ ? guide_.busy() ? ro::kTrying : guide_.step() == PhoneGuide::Find ? ro::kFindPhone : ro::kNextStep : busy_ ? ro::kTrying : ro::kTry : last ? one_ ? ro::kDone : ro::kFinish : ro::kContinue, true, !can_continue() ? nullptr : trying ? std::function<void()>([this] { if (by_phone_) guide_.next(); else tryout(); }) : std::function<void()>(on));
}
