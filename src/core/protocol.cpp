// SPDX-License-Identifier: GPL-3.0-only
#include "core/protocol.h"
#include <cmath>
#include "core/json.h"
using js::JsonArray; using js::JsonObject;
template <class T> static void put(JsonObject& o, const wchar_t* k, const std::optional<T>& v) { if (v) o.Insert(k, js::n(double(*v))); }
template <class T> static void get(const JsonObject& o, const wchar_t* k, std::optional<T>& v) { if (auto n = js::num(o, k)) v = T(*n); }
template <class T> static bool en(const JsonObject& o, const wchar_t* k, int max, T& v) { auto n = js::num(o, k); if (!n || *n < 0 || *n > max) return false; v = T(int(*n)); return true; }

std::string encode(const Snapshot& s) {
  JsonObject o; JsonArray h;
  for (auto& r : s.last24h) { JsonArray a; a.Append(js::n(double(r.t_ms))); a.Append(js::n(r.mgdl)); a.Append(js::n(int(r.trend))); h.Append(a); }
  o.Insert(L"h", h); o.Insert(L"fresh", js::n(int(s.fresh))); put(o, L"delta", s.delta); put(o, L"predict", s.predict); o.Insert(L"source", js::n(int(s.source))); o.Insert(L"demo", js::b(s.demo)); o.Insert(L"clock", js::n(int(s.clock))); o.Insert(L"from", js::n(int(s.from))); o.Insert(L"off", js::n(double(s.clock_off)));
  JsonObject e; auto& x = s.extras; put(e, L"iob", x.iob_u); put(e, L"cob", x.cob_g); put(e, L"basal", x.basal_uh); put(e, L"res", x.reservoir_u); put(e, L"dose", x.last_dose_u); put(e, L"sensor", x.sensor_ms); put(e, L"cannula", x.cannula_ms); put(e, L"insulin", x.insulin_ms); put(e, L"dose_t", x.last_dose_ms); put(e, L"carbs", x.carbs_g); put(e, L"carbs4", x.carbs_4h); put(e, L"carbs_t", x.carbs_ms); o.Insert(L"x", e);
  JsonObject a; a.Insert(L"kind", js::n(int(s.alarm.kind))); a.Insert(L"stage", js::n(s.alarm.stage)); a.Insert(L"level", js::n(s.alarm.level)); a.Insert(L"since", js::n(double(s.alarm.since_ms))); a.Insert(L"snoozed", js::b(s.alarm.snoozed)); o.Insert(L"alarm", a);
  if (s.low) { JsonObject l; l.Insert(L"step", js::n(int(s.low->step))); l.Insert(L"left", js::n(s.low->seconds_left)); l.Insert(L"round", js::n(s.low->round)); l.Insert(L"urgent", js::b(s.low->urgent)); o.Insert(L"low", l); }
  return js::text(o);
}
std::optional<Snapshot> decode_snapshot(std::string_view t) {
  auto o = js::object(t); if (!o) return {};
  auto h = js::arr(*o, L"h"); auto x = js::obj(*o, L"x"); auto a = js::obj(*o, L"alarm"); if (!h || !x || !a) return {};
  Snapshot s; s.last24h.reserve(h->Size());
  for (auto const& v : *h) {
    if (v.ValueType() != js::JsonValueType::Array) return {};
    auto r = v.GetArray(); if (r.Size() != 3) return {};
    for (auto const& q : r) if (q.ValueType() != js::JsonValueType::Number) return {};
    auto at = js::number(r.GetAt(0)), mg = js::number(r.GetAt(1)), dir = js::number(r.GetAt(2)); if (!at || !mg || !dir || std::fabs(*at) > 9e15 || *mg < 0 || *mg > 2000 || *dir < 0 || *dir > int(Trend::Unknown)) return {};
    s.last24h.push_back({int64_t(*at), int(*mg), Trend(int(*dir))});
  }
  if (!en(*o, L"fresh", 2, s.fresh) || !en(*o, L"source", 4, s.source) || !en(*a, L"kind", 7, s.alarm.kind) || !en(*a, L"stage", 3, s.alarm.stage)) return {}; en(*a, L"level", 3, s.alarm.level);
  get(*o, L"delta", s.delta); get(*o, L"predict", s.predict); s.demo = js::boolean(*o, L"demo").value_or(false); en(*o, L"clock", 2, s.clock); en(*o, L"from", 1, s.from); if (auto off = js::num(*o, L"off"); off && std::fabs(*off) < 4e12) s.clock_off = int64_t(*off);
  auto& e = s.extras; get(*x, L"iob", e.iob_u); get(*x, L"cob", e.cob_g); get(*x, L"basal", e.basal_uh); get(*x, L"res", e.reservoir_u); get(*x, L"dose", e.last_dose_u); get(*x, L"sensor", e.sensor_ms); get(*x, L"cannula", e.cannula_ms); get(*x, L"insulin", e.insulin_ms); get(*x, L"dose_t", e.last_dose_ms); get(*x, L"carbs", e.carbs_g); get(*x, L"carbs4", e.carbs_4h); get(*x, L"carbs_t", e.carbs_ms);
  s.alarm.since_ms = int64_t(js::num(*a, L"since").value_or(0)); s.alarm.snoozed = js::boolean(*a, L"snoozed").value_or(false);
  if (auto l = js::obj(*o, L"low")) { LowView w; if (!en(*l, L"step", 3, w.step)) return {}; w.seconds_left = int(js::num(*l, L"left").value_or(0)); w.round = int(js::num(*l, L"round").value_or(1)); w.urgent = js::boolean(*l, L"urgent").value_or(false); s.low = w; }
  return s;
}
static const char* kCmd[] = {"snooze", "took_carbs", "reload", "quit", "forget", "try"};
std::string encode(Command c) { auto s = std::string("{\"cmd\":\"") + kCmd[c.kind] + "\""; if (c.kind == Command::TryAlarm) s += std::format(",\"force\":{},\"volume\":{}", std::clamp(c.force, 0, 2), int(std::clamp(c.volume, 0.f, 1.f) * 100 + .5f)); return s + "}"; }
std::optional<Command> decode_command(std::string_view t) {
  auto o = js::object(t); if (!o) return {}; auto s = js::str(*o, L"cmd"); if (!s) return {};
  for (int i = 0; i < int(std::size(kCmd)); ++i) if (*s == kCmd[i]) { Command c{Command::Kind(i)}; if (auto n = js::num(*o, L"force")) c.force = int(std::clamp(*n, 0.0, 2.0)); if (auto n = js::num(*o, L"volume")) c.volume = float(std::clamp(*n, 0.0, 100.0) / 100); return c; }
  return {};
}
