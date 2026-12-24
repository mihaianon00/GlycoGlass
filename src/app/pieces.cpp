// SPDX-License-Identifier: GPL-3.0-only
#include "app/pieces.h"
#include "app/christmas.h"
#include "app/ring_view.h"
#include "app/hud_view.h"
#include "app/play_pieces.h"
#include "core/edit_ops.h"
#include "core/season.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include "core/trend.h"
#include <windows.h>
#include <algorithm>
#include <format>
#include <numbers>
using enum PieceKind;
static SYSTEMTIME local(int64_t ms) { uint64_t t = uint64_t(ms + 11'644'473'600'000) * 10'000; FILETIME f{DWORD(t), DWORD(t >> 32)}; SYSTEMTIME u, l; FileTimeToSystemTime(&f, &u); SystemTimeToTzSpecificLocalTime(nullptr, &u, &l); return l; }
int64_t day_start_ms(int64_t now) { auto l = local(now); return now - (((l.wHour * 60ll + l.wMinute) * 60 + l.wSecond) * 1000 + l.wMilliseconds); }
static std::wstring clock_text(int64_t ms) { auto l = local(ms); return std::format(L"{}:{:02}", l.wHour, l.wMinute); }
const wchar_t* piece_name(PieceKind k) {
  static const wchar_t* n[] = {ro::kValue, ro::kDelta, ro::kPredict, ro::kGraph, ro::kAge, ro::kRange, ro::kMean, ro::kIob, ro::kCob, ro::kDose, ro::kSensor, ro::kBasal, ro::kCannula, ro::kPen, ro::kReservoir, ro::kText, ro::kXmasTo, ro::kBoxPiece, ro::kRingPiece, ro::kStatePiece, ro::kNoticesWord, ro::kHudPiece, ro::kPieceMachine, ro::kPiecePre, ro::kPiecePlay, ro::kPieceBoard, ro::kStarsTitle, ro::kUnwell, ro::kPieceMomo, ro::kSpaceDay, ro::kControlName, ro::kSpaceKeysName}; return n[int(k)];
}
// Titlurile puse de noi urmează limba programului, oricând a fost făcut panoul; cele scrise de om rămân cum sunt
static std::wstring our_title(const std::wstring& w) {
  static const std::pair<const wchar_t*, const wchar_t*> v[] = {{L"SISTEM", L"SYSTEM"}, {L"NOTIFICĂRI", L"NOTIFICATIONS"}, {L"DIABET", L"DIABETES"}, {L"ULTIMELE 4 ORE", L"LAST 4 HOURS"}, {L"ÎNAINTE DE MECI", L"BEFORE THE MATCH"}, {L"TIMP DE JOC", L"PLAY TIME"}, {L"Glicemie", L"Glucose"}}; bool en = speak_english(); std::wstring flat; for (wchar_t q : w) if (q != 0x2009) flat += q; for (auto& p : v) if (flat == (en ? p.first : p.second)) { std::wstring to = en ? p.second : p.first; if (flat.size() == w.size()) return to; std::wstring z; for (wchar_t q : to) { if (!z.empty()) z += wchar_t(0x2009); z += q; } return z; } return w;
}
static const wchar_t* trend_word(const Snapshot& s) {
  auto t = s.last24h.empty() ? Trend::Unknown : s.last24h.back().trend; int d = s.delta.value_or(0);
  if (t == Trend::Unknown) t = d > 10 ? Trend::SingleUp : d > 5 ? Trend::FortyFiveUp : d < -10 ? Trend::SingleDown : d < -5 ? Trend::FortyFiveDown : Trend::Flat;
  return t <= Trend::SingleUp ? ro::kRisingFast : t == Trend::FortyFiveUp ? ro::kRising : t == Trend::Flat ? ro::kSteady : t == Trend::FortyFiveDown ? ro::kFallingSlow : ro::kFallingWord;
}
PieceText piece_text(PieceKind k, const Snapshot& s, const Settings& set, int64_t now) {
  PieceText p{L"", piece_name(k)}; const Reading* r = s.last24h.empty() ? nullptr : &s.last24h.back(); auto f = freshness_of(s, now); bool stale = f == Freshness::Stale; auto& e = s.extras;
  auto unit = [&](const std::optional<double>& v, int dec, const wchar_t* u, const wchar_t* none, bool needs_fresh) { return v && !(needs_fresh && stale) ? number_ro(*v, dec) + u : std::wstring(none); };
  auto age = [&](const std::optional<int64_t>& v, const wchar_t* none) { return v ? minutes_text(now - *v) : std::wstring(none); };
  switch (k) {
    case Hud: case Ring: { auto v = piece_text(Value, s, set, now); p.main = v.main; p.struck = v.struck; p.label = v.label; break; } case System: case Notes: case Machine: case PreGame: case PlayTime: case Board: case Stars: case Unwell: case Momo: break;
    case Value: if (!r) { p.main = ro::kNoData; p.label = L""; break; } p.main = format_value(r->mgdl, set.mmol); p.struck = stale; p.label = stale ? ro::kNoData : r->mgdl < set.target_lo ? ro::kBelow : r->mgdl > set.target_hi ? ro::kAbove : ro::kInTarget; break;
    case Delta: if (stale || !s.delta) p.main = ro::kUnavailable; else { p.main = delta_text(*s.delta, set.mmol) + L" " + unit_text(set.mmol); p.label = trend_word(s); } break;
    case Predict15: p.label = ro::kIn15Label; p.main = stale || !s.predict ? std::wstring(ro::kUnavailable) : L"≈ " + format_value(*s.predict, set.mmol); break;
    case Graph: break;
    case Age: p.label = ro::kTitle; p.main = r ? fill(ro::kAgo, minutes_text(now - r->t_ms)) + (f != Freshness::Fresh && !set.hide_stale_warning ? ro::kOldData : L"") : std::wstring(ro::kNever); break;
    case InRange: case MeanToday: {
      const std::wstring limit_ = format_value(70, set.mmol); auto from = day_start_ms(now); auto it = std::find_if(s.last24h.begin(), s.last24h.end(), [&](auto& x) { return x.t_ms >= from; }); auto d = day_stats({it, s.last24h.end()}, set.target_lo, set.target_hi);
      if (k == InRange) { p.label = ro::kRangeLabel; p.main = d ? std::to_wstring(d->in_range_pct) + L"%" : ro::kNA; if (d) { int m = minutes_below({it, s.last24h.end()}, 70); p.extra = std::vformat(ro::kUnder70, std::make_wformat_args(std::as_const(limit_), std::as_const(m))); p.warn = m > 0; } } else p.main = d ? format_value(d->mean, set.mmol) : ro::kUnavailable; break;
    }
    case Iob: p.main = unit(e.iob_u, 1, L" U", ro::kUnavailable, true); break;
    case Cob: p.main = unit(e.cob_g, 0, L" g", ro::kNA, true); break;
    case LastDose: p.main = e.last_dose_u && e.last_dose_ms ? number_ro(*e.last_dose_u, 2) + L" U, " + (now - *e.last_dose_ms < 20 * 60 * kMinute ? clock_text(*e.last_dose_ms) : fill(ro::kAgo, minutes_text(now - *e.last_dose_ms))) : ro::kUnavailable; break;
    case SensorAge: p.main = age(e.sensor_ms, ro::kNA); break;
    case Basal: p.main = unit(e.basal_uh, 2, L" U/h", ro::kUnavailable, true); break;
    case CannulaAge: p.main = age(e.cannula_ms, ro::kUnavailable); break;
    case InsulinAge: p.main = age(e.insulin_ms, ro::kUnavailable); break;
    case Reservoir: p.main = unit(e.reservoir_u, 0, L" U", ro::kUnavailable, true); break;
    case Text: p.label = L""; break;
    case Christmas: { auto l = local(now); int n = days_to_christmas({l.wYear, l.wMonth, l.wDay}); if (n) p.main = std::to_wstring(n); p.label = n ? ro::kXmasTo : ro::kXmasDay; break; }
    case MusicBox: p.main = ro::kSong; break;
  }
  return p;
}
std::wstring banner_text(const Widget& w, const Snapshot& s, const Settings& set, Look l) {
  auto it = std::find_if(set.widgets.begin(), set.widgets.end(), [](auto& x) { return std::any_of(x.pieces.begin(), x.pieces.end(), [](auto& p) { return p.kind == Value || p.kind == Ring || p.kind == Hud; }); }); if (it == set.widgets.end()) it = set.widgets.begin();
  if (it == set.widgets.end() || it->id != w.id) return {};
  std::vector<std::wstring> v; if (l.guard_lost) v.push_back(ro::kNoGuard); if (s.demo) v.push_back(ro::kDemo);
  if (!l.guard_lost && s.clock == ClockState::Doubt) v.push_back(ro::kClockDoubt); else if (!l.guard_lost && s.clock == ClockState::Fixed) v.push_back(ro::kClockWrong + minutes_text(std::llabs(s.clock_off)));
  if (!set.alarms.very_low.on) v.push_back(ro::kAlarmOff); else if (!set.alarms.very_low.sound) v.push_back(ro::kAlarmMute); if (set.hide_stale_warning) v.push_back(ro::kStaleOff);
  if (!l.guard_lost && !s.demo) { if (s.source == FetchStatus::SecretRejected || s.source == FetchStatus::Denied) v.push_back(s.from == From::Phone ? ro::kPhoneDenied : ro::kKeyBad); else if (s.source == FetchStatus::BadResponse) v.push_back(ro::kBad); else if (s.source == FetchStatus::Offline && s.fresh != Freshness::Fresh) v.push_back(s.from == From::Phone ? ro::kPhoneOffline : ro::kOffline); }
  std::wstring r; for (auto& x : v) r += (r.empty() ? L"" : L" · ") + x; return r;
}
RectF content_area(const Widget& w, bool banner) { return {0, 0, float(w.rc.w), float(w.rc.h) - (banner ? 26 : 0)}; }
static double option(const Piece& p, const char* k, double def, double lo, double hi) { auto i = p.opt.find(k); if (i == p.opt.end()) return def; double v = atof(i->second.c_str()); return v >= lo && v <= hi ? v : def; }
static void fit(Canvas& c, const std::wstring& t, RectF r, TextStyle st) { while (st.size > 9 && c.measure(t, st) > r.w) st.size *= .93f; c.text(t, r, st); }
static uint32_t state_color(int v, const Settings& s, const Theme& t) { return v < s.target_lo ? t.low : v > s.target_hi ? t.high : t.ok; }

Glance glance(const Snapshot& s, const Settings& set, const Theme& t, bool lost, bool hidden, int64_t now) {
  Glance g; g.color = t.ink; if (lost) g.warn = ro::kNoAlarms; else if (!set.alarms.very_low.on) g.warn = ro::kNoAlarms; else if (s.source == FetchStatus::SecretRejected || s.source == FetchStatus::Denied) g.warn = ro::kKeyBad;
  if (s.last24h.empty()) { g.none = true; g.value = ro::kNoData; return g; } if (hidden) { g.value = ro::kHidden; return g; }
  auto& r = s.last24h.back(); auto f = freshness_of(s, now); g.value = format_value(r.mgdl, set.mmol); g.struck = f == Freshness::Stale; g.old = f != Freshness::Fresh; g.color = state_color(r.mgdl, set, t); g.age = minutes_text(now - r.t_ms);
  if (g.struck) { g.color = with_alpha(t.ink, .8f); if (g.warn.empty()) g.warn = s.clock == ClockState::Doubt ? ro::kClockWord : ro::kNoData; return g; } if (g.old && g.warn.empty() && !set.hide_stale_warning) g.warn = ro::kOldWord; if (g.warn.empty() && s.clock == ClockState::Fixed) g.warn = ro::kClockWord; if (s.delta) g.delta = delta_text(*s.delta, set.mmol); g.soon = L"15′: " + (s.predict ? format_value(*s.predict, set.mmol) : std::wstring(L"–")); g.soon_color = !s.predict || (*s.predict >= set.target_lo && *s.predict <= set.target_hi) ? t.ink : state_color(*s.predict, set, t); g.trend = r.trend == Trend::Unknown ? -1 : int(r.trend); return g;
}
static void draw_graph(Canvas& c, RectF r, const Piece& p, const Snapshot& s, const Settings& set, const Theme& t, int64_t now) {
  double hours = option(p, "hours", 4, 1, 24); float width = float(option(p, "line", 2.6, 1, 6)); int64_t t0 = now - int64_t(hours * 60) * kMinute, t1 = now + int64_t(hours * 60 * .09) * kMinute + 12 * kMinute; int lo = set.target_lo - 15, hi = set.target_hi + 15;
  for (auto& x : s.last24h) if (x.t_ms >= t0) { lo = std::min(lo, x.mgdl - 8); hi = std::max(hi, x.mgdl + 8); }
  bool axis = r.h > 90; float left = 32, bottom = axis ? 24.f : 4.f; RectF g{r.x + left, r.y + 4, r.w - left - 6, r.h - bottom - 4}; if (g.w < 20 || g.h < 12) return;
  auto Y = [&](int v) { return g.y + g.h * float(hi - v) / float(hi - lo); }; auto X = [&](int64_t m) { return g.x + g.w * float(double(m - t0) / double(t1 - t0)); };
  float a = Y(set.target_hi), b = Y(set.target_lo); c.fill({g.x, a, g.w, b - a}, 4, with_alpha(t.ok, .13f)); uint32_t dash = with_alpha(t.bright ? t.ink : 0xFFFFFFFF, .33f); c.line({g.x, a}, {g.x + g.w, a}, dash, 1, true); c.line({g.x, b}, {g.x + g.w, b}, dash, 1, true);
  TextStyle small{11, with_alpha(t.ink, .8f), 500, Align::Right}; c.text(format_value(set.target_hi, set.mmol), {r.x, a - 9, left - 6, 18}, small); c.text(format_value(set.target_lo, set.mmol), {r.x, b - 9, left - 6, 18}, small);
  if (axis) { int step = 1; while (hours / step > std::max(2.0, g.w / 70.0)) ++step; small.h = Align::Center; auto h0 = local(t0); int64_t m = t0 - (h0.wMinute * 60ll + h0.wSecond) * 1000 + 60 * kMinute; for (; m <= t1; m += 60 * kMinute) if (local(m).wHour % step == 0) { float x = X(m); if (x > g.x + 14 && x < g.x + g.w - 8) c.text(clock_text(m), {x - 26, g.y + g.h + 5, 52, 18}, small); } }
  c.clip({g.x, r.y, g.w + 8, r.h}); std::vector<Pt> v; uint32_t col = t.ok; const Reading* prev = nullptr;
  for (auto& x : s.last24h) {
    if (x.t_ms < t0 - 6 * kMinute) continue; auto k = state_color(x.mgdl, set, t); Pt q{X(x.t_ms), Y(x.mgdl)}; bool gap = prev && x.t_ms - prev->t_ms > 15 * kMinute;
    if (gap || k != col) { if (!gap && prev) v.push_back(q); c.path(v, col, width); v.clear(); col = k; } v.push_back(q); prev = &x;
  }
  c.path(v, col, width);
  if (prev) {
    Pt q{X(prev->t_ms), Y(prev->mgdl)}; if (freshness_of(s, now) != Freshness::Stale) { if (s.predict) for (int i = 1; i <= 5; ++i) { int64_t m = prev->t_ms + i * (now + 15 * kMinute - prev->t_ms) / 5; float y = q.y + (Y(std::clamp(*s.predict, lo, hi)) - q.y) * i / 5.f; float x = X(m); if (x - q.x > 5) c.ring({x, y}, 2.2f, with_alpha(t.ink, .75f - i * .1f), 1.1f); } c.circle(q, width + 3.2f, 0xFFFFFFFF); c.circle(q, width + 1.4f, state_color(prev->mgdl, set, t)); }
  }
  c.unclip();
}
static void draw_days(Canvas& c, RectF r, float k, const Theme& t, int64_t now) {
  auto l = local(now); Day d{l.wYear, l.wMonth, l.wDay}; int n = days_to_christmas(d); float h = r.h; auto line = christmas_line(d); fit(c, n ? ro::kXmasTo : ro::kXmasDay, {r.x, r.y, r.w, h * .2f}, {std::clamp(h * .13f, 11.f, 18.f) * k, t.ink, 700});
  if (!n) { fit(c, line, {r.x, r.y + h * .24f, r.w, h * .6f}, {std::clamp(h * .3f, 14.f, 40.f) * k, t.accent, 700}); return; }
  TextStyle big{std::clamp(h * .5f, 18.f, 90.f) * k, t.accent, 700}, word{std::clamp(h * .18f, 12.f, 28.f) * k, t.ink, 600}; auto s = std::to_wstring(n); while (big.size > 14 && c.measure(s, big) + c.measure(days_word(n), word) + 14 > r.w) { big.size *= .93f; word.size *= .95f; }
  float w = c.measure(s, big); c.text(s, {r.x, r.y + h * .2f, w + 4, h * .58f}, big); c.text(days_word(n), {r.x + w + 12, r.y + h * .24f, r.w - w - 12, h * .54f}, word); fit(c, line, {r.x, r.y + h * .8f, r.w, h * .2f}, {std::clamp(h * .12f, 11.f, 17.f) * k, with_alpha(t.ink, .9f), 500});
}
static void draw_box(Canvas& c, RectF r, float k, const Theme& t, Look l) {
  float b = std::min(r.h * .56f, r.w * .3f), g = b * .22f; RectF q{r.x, r.y, b, b}; c.fill(q, b * .26f, 0x1D6A49FF); draw_fir(c, {q.x + b / 2, q.y + b * .84f}, b / 215, 0x58C48AFF); float x = r.x + b + g, w = r.w - b - g, p = b * .62f; w -= p + g;
  fit(c, ro::kSong, {x, r.y, w, b * .54f}, {std::clamp(b * .27f, 11.f, 21.f) * k, t.ink, 700}); fit(c, ro::kBoxPiece, {x, r.y + b * .5f, w, b * .4f}, {std::clamp(b * .2f, 10.f, 16.f) * k, with_alpha(t.ink, .85f), 500});
  Pt m{r.x + r.w - p / 2, r.y + b / 2}; c.circle(m, p / 2, 0xC9262EFF); c.glyph(l.playing ? 0xE769 : 0xE768, {m.x - p / 2, m.y - p / 2, p, p}, p * .42f, 0xFFFFFFFF); RectF e{r.x, r.y + r.h - std::max(6.f, r.h * .14f), r.w, 6}; c.fill(e, 3, with_alpha(t.ink, .28f)); if (l.song > 0) c.fill({e.x, e.y, std::max(6.f, e.w * l.song / 1000), 6}, 3, t.accent);
}
void draw_piece(Canvas& c, RectF r, const Piece& p, const Snapshot& s, const Settings& set, const Theme& t, Look l, int64_t now) {
  auto x = piece_text(p.kind, s, set, now); float k = float(option(p, "size", 1, .6, 1.8)); uint32_t soft = with_alpha(t.ink, .78f); bool number = p.kind != Age && p.kind != Text; if (l.hidden && number) { x.main = ro::kHidden; x.struck = false; if (p.kind == Value || p.kind == Delta) x.label = L""; }
  if (play_piece(p.kind)) { draw_play_piece(c, r, p, s, set, t, l, now); return; }
  switch (p.kind) {
    case Christmas: draw_days(c, r, k, t, now); return; case MusicBox: draw_box(c, r, k, t, l); return; case Ring: draw_ring(c, r, s, set, t, l, now); return; case Hud: draw_hud(c, r, hud_items(set, s, l, now), s, set, t, l, now, l.ornament); return; case System: draw_state(c, r, l.sys ? *l.sys : SysInfo{}, t); return; case Notes: draw_notes(c, r, l.notes, t, l.hidden, now); return;
    case Text: { auto i = p.opt.find("text"); std::wstring w; if (i != p.opt.end()) { w.resize(i->second.size()); w.resize(MultiByteToWideChar(CP_UTF8, 0, i->second.data(), int(i->second.size()), w.data(), int(w.size()))); } if (t.neon) { std::wstring z; for (wchar_t q : w) { if (!z.empty()) z += L'\u2009'; z += q; } w = z; } c.text(w.empty() ? ro::kText : our_title(w), r, {15 * k, t.neon ? t.accent : t.ink, t.neon ? 700 : 600, Align::Left, Align::Center, false, true}); return; }
    case Age: { float sz = std::clamp(r.h * .5f, 10.f, 16.f) * k; TextStyle a{sz, t.ink, 700}, b{sz * .95f, x.main.find(ro::kOldData) != x.main.npos ? t.high : soft, 600, Align::Right}; float w = c.measure(x.label, a) + 12; if (r.w - w > 60) { c.text(x.label, r, a); fit(c, x.main, {r.x + w, r.y, r.w - w, r.h}, b); } else fit(c, x.main, r, b); return; }
    case Graph: if (l.hidden) c.text(ro::kHidden, r, {24, soft, 700, Align::Center}); else draw_graph(c, r, p, s, set, t, now); return;
    case Value: {
      bool none = s.last24h.empty(); uint32_t col = none || x.struck ? soft : l.hidden ? t.ink : state_color(s.last24h.back().mgdl, set, t); bool lab = r.h > 64 && !x.label.empty(); float h = lab ? r.h - 20 : r.h; TextStyle st{std::min(h * .98f, 150.f) * k, col, 700, Align::Left, Align::Center, x.struck};
      bool arrow = !none && !x.struck && !l.hidden && s.last24h.back().trend != Trend::Unknown; float aw = arrow ? std::min(h * .5f, r.w * .24f) : 0; if (none) st.size = std::min(st.size, 34.f); while (st.size > 12 && c.measure(x.main, st) + aw * 1.35f > r.w) st.size *= .95f;
      float w = c.measure(x.main, st); c.text(x.main, {r.x, r.y - h * .1f, r.w, h * 1.2f}, st); if (arrow) draw_arrow(c, {r.x + w + aw * .85f, r.y + h * .54f}, aw, int(s.last24h.back().trend), col); if (lab) fit(c, x.label, {r.x + 3, r.y + r.h - 20, r.w - 3, 20}, {14, x.struck ? t.high : soft, 600}); return;
    }
    case Delta: case Predict15: { float sz = std::clamp(r.h * .42f, 12.f, 26.f) * k; bool na = x.main == ro::kUnavailable; fit(c, x.main, {r.x, r.y, r.w, r.h * .56f}, {na ? sz * .75f : sz, na ? soft : t.ink, 700}); fit(c, x.label, {r.x, r.y + r.h * .54f, r.w, r.h * .42f}, {std::clamp(r.h * .29f, 10.f, 15.f) * k, soft, 500}); return; }
    default: {
      if (t.neon && r.w > r.h * 4.2f) { bool na = x.main.starts_with(ro::kNA); float z = std::clamp(r.h * .46f, 10.f, 17.f) * k; TextStyle v{na ? z * .85f : z, na ? soft : t.ink, 750, Align::Right}; fit(c, x.label, {r.x, r.y, r.w * .52f, r.h}, {z, soft, 500}); if (x.warn && !l.hidden) { v.size *= .86f; fit(c, x.main + L" · " + x.extra, {r.x + r.w * .36f, r.y, r.w * .64f, r.h}, v); return; } fit(c, x.main, {r.x + r.w * .40f, r.y, r.w * .60f, r.h}, v); return; }
      c.fill(r, std::min(14.f, r.h * .22f), with_alpha(t.ink, .10f)); float pad = std::min(12.f, r.w * .08f); RectF q{r.x + pad, r.y + r.h * .12f, r.w - 2 * pad, r.h * .76f}; bool na = x.main.starts_with(ro::kNA);
      fit(c, x.label, {q.x, q.y, q.w, q.h * .42f}, {std::clamp(r.h * .19f, 9.f, 14.f) * k, soft, 600}); TextStyle big{std::clamp(r.h * .31f, 11.f, 26.f) * k * (na ? .72f : 1), na ? soft : t.ink, 700}; fit(c, x.main, {q.x, q.y + q.h * .42f, q.w, q.h * .58f}, big); if (!x.extra.empty() && !l.hidden) { float w = c.measure(x.main, big) + 8; if (q.w - w > 34) fit(c, x.extra, {q.x + w, q.y + q.h * .46f, q.w - w, q.h * .54f}, {std::clamp(r.h * .17f, 9.f, 13.f) * k, x.warn ? t.high : soft, x.warn ? 700 : 550, Align::Right}); }
      if (p.kind == InRange && !l.hidden && !na) { float v = float(_wtoi(x.main.c_str())) / 100; RectF b{q.x, r.y + r.h - 8, q.w, 4}; c.fill(b, 2, with_alpha(t.ink, .2f)); if (v > 0) c.fill({b.x, b.y, std::max(4.f, b.w * v), 4}, 2, t.ok); }
    }
  }
}
void draw_widget(Canvas& c, const Widget& w, const Snapshot& s, const Settings& set, const Theme& t, Look l, int64_t now) {
  auto b = banner_text(w, s, set, l); auto a = content_area(w, !b.empty() && find_piece(w, Hud) < 0); for (auto& p : w.pieces) draw_piece(c, {a.x + p.rc.x * a.w, a.y + p.rc.y * a.h, p.rc.w * a.w, p.rc.h * a.h}, p, s, set, t, l, now);
  if (int h = find_piece(w, Hud); !b.empty() && h >= 0) { auto& q = w.pieces[size_t(h)].rc; auto f = hud_fit({a.x + q.x * a.w, a.y + q.y * a.h, q.w * a.w, q.h * a.h}); TextStyle z{13.5f * f.k, l.guard_lost ? t.low : t.high, 700, Align::Center}; float bw = std::min(c.measure(b, z) + 30 * f.k, 700 * f.k); Pt m = f.to({kHudMid.x, 22}); c.fill({m.x - bw / 2, m.y - 14 * f.k, bw, 28 * f.k}, 12 * f.k, t.bright ? 0xFFF6FAD0 : 0x04101EC0); fit(c, b, {m.x - bw / 2 + 8 * f.k, m.y - 14 * f.k, bw - 16 * f.k, 28 * f.k}, z); }
  else if (!b.empty()) fit(c, b, {18, a.h - 2, a.w - 36, 22}, {12.5f, l.guard_lost ? t.low : t.high, 700, Align::Center});
}
