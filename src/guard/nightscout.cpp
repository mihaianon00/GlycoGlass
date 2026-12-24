// SPDX-License-Identifier: GPL-3.0-only
#include "guard/nightscout.h"
#include "core/json.h"
#include "core/runtime.h"
#include "guard/http.h"
#include <windows.h>
#include <bcrypt.h>
#include <algorithm>
#include <format>

static bool local(std::string_view host) { return this_laptop(host); }
std::string normalize_url(std::string_view in) {
  std::string s(in); auto ws = " \t\r\n";
  s.erase(0, std::min(s.find_first_not_of(ws), s.size())); if (auto p = s.find_last_not_of(ws); p != s.npos) s.resize(p + 1);
  s = s.substr(0, s.find_first_of("?#")); while (!s.empty() && s.back() == '/') s.pop_back();
  std::string low = s; std::transform(low.begin(), low.end(), low.begin(), [](char c) { return c >= 'A' && c <= 'Z' ? char(c + 32) : c; });
  bool http = low.starts_with("http://"); if (http) s.erase(0, 7); else if (low.starts_with("https://")) s.erase(0, 8);
  if (s.empty()) return {};
  auto host = s.substr(0, s.find_first_of(":/"));
  return (http && local(host) ? "http://" : "https://") + s;
}

static std::string sha1_hex(std::string_view s) {
  BYTE d[20]{}; BCryptHash(BCRYPT_SHA1_ALG_HANDLE, nullptr, 0, reinterpret_cast<PUCHAR>(const_cast<char*>(s.data())), ULONG(s.size()), d, 20);
  std::string r; for (auto x : d) r += std::format("{:02x}", x); return r;
}
Extras parse_properties(std::string_view t) {
  Extras e; auto o = js::object(t); if (!o) return e;
  auto at = [&](const js::JsonObject& x) -> std::optional<int64_t> { if (js::boolean(x, L"found") == false) return {}; auto n = js::num(x, L"treatmentDate"); if (!n || *n <= 0) return {}; return int64_t(*n); };
  if (auto x = js::obj(*o, L"iob")) e.iob_u = js::num(*x, L"iob");
  if (auto x = js::obj(*o, L"cob")) e.cob_g = js::num(*x, L"cob");
  if (auto x = js::obj(*o, L"basal")) if (auto c = js::obj(*x, L"current")) { e.basal_uh = js::num(*c, L"totalbasal"); if (!e.basal_uh) e.basal_uh = js::num(*c, L"basal"); }
  if (auto x = js::obj(*o, L"pump")) if (auto p = js::obj(*x, L"pump")) e.reservoir_u = js::num(*p, L"reservoir");
  if (auto x = js::obj(*o, L"sage")) for (auto k : {L"Sensor Start", L"Sensor Change"}) if (auto s = js::obj(*x, k)) if (auto m = at(*s)) e.sensor_ms = std::max(e.sensor_ms.value_or(0), *m);
  if (auto x = js::obj(*o, L"cage")) e.cannula_ms = at(*x);
  if (auto x = js::obj(*o, L"iage")) e.insulin_ms = at(*x);
  return e;
}
static std::optional<int64_t> iso_time(const std::string& c) {
  int y, mo, d, h, mi, s; if (sscanf_s(c.c_str(), "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &s) != 6) return {};
  using namespace std::chrono; year_month_day day{year(y), month(unsigned(mo)), std::chrono::day(unsigned(d))}; if (!day.ok()) return {};
  int64_t ms = duration_cast<milliseconds>((sys_days(day) + hours(h) + minutes(mi) + seconds(s)).time_since_epoch()).count();
  if (auto p = c.find_first_of("+-", 19); p != c.npos) { int oh = 0, om = 0; if (sscanf_s(c.c_str() + p + 1, "%2d:%2d", &oh, &om) >= 1) ms -= (c[p] == '-' ? -1 : 1) * int64_t(oh * 60 + om) * 60'000; }
  return ms;
}
void parse_last_dose(std::string_view t, Extras& e) {
  auto a = js::array(t); if (!a || !a->Size() || a->GetAt(0).ValueType() != js::JsonValueType::Object) return; auto o = a->GetObjectAt(0); auto u = js::num(o, L"insulin"); auto c = js::str(o, L"created_at"); if (!u || !c) return; if (auto ms = iso_time(*c)) { e.last_dose_u = u; e.last_dose_ms = ms; }
}
void parse_carbs(std::string_view t, int64_t now, Extras& e) {  // ultima masă notată și cât s-a mâncat în ultimele 4 ore
  auto a = js::array(t); if (!a) return; double sum = 0; for (auto const& v : *a) { if (v.ValueType() != js::JsonValueType::Object) continue; auto o = v.GetObject(); auto g = js::num(o, L"carbs"); auto c = js::str(o, L"created_at"); if (!g || *g <= 0 || !c) continue; auto ms = iso_time(*c); if (!ms || *ms > now + 5 * 60'000) continue; if (!e.carbs_ms || *ms > *e.carbs_ms) { e.carbs_g = g; e.carbs_ms = ms; } if (now - *ms <= 4 * 3'600'000ll) sum += *g; } if (sum > 0) e.carbs_4h = sum;
}
static bool is_token(const std::string& k) { if (k.size() < 18 || k[k.size() - 17] != '-') return false; return k.find_first_not_of("0123456789abcdef", k.size() - 16) == k.npos; }  // „nume-0123456789abcdef”: cheie de citire; altfel e parola site-ului
FetchResult fetch_glucose(const std::string& raw, std::string_view secret, int64_t since, int tmo, Way& way) {
  way = {};
  FetchResult r; auto url = normalize_url(raw); if (url.empty()) { r.status = FetchStatus::BadResponse; return r; }
  std::string key(secret), query, header;
  if (is_token(key)) query = "&token=" + std::string(winrt::to_string(winrt::Windows::Foundation::Uri::EscapeComponent(winrt::to_hstring(key)))); else if (!key.empty()) header = "api-secret: " + sha1_hex(key);
  auto path = std::format("{}/api/v1/entries/sgv.json?find%5Bdate%5D%5B%24gte%5D={}&count=1500", url, since);
  auto a = http_get(path + query, header, tmo); bool rejected = false;
  if ((a.code == 401 || a.code == 403) && !key.empty()) { query.clear(); header.clear(); a = http_get(path, "", tmo); rejected = a.code == 200; }
  if (a.code == 0) { http_other_way(); return r; }
  if (a.code == 401 || a.code == 403) { r.status = FetchStatus::Denied; return r; }
  if (a.code != 200 || !js::array(a.body)) { r.status = FetchStatus::BadResponse; return r; }
  r.status = rejected ? FetchStatus::SecretRejected : FetchStatus::Ok; r.readings = parse_sgv(a.body); r.server_ms = a.date_ms; r.server_tick = a.tick; way = {url, query, header, true}; return r;
}
// Datele suplimentare vin după ce glicemia a fost deja dată mai departe: nu au voie s-o strice și nici s-o întârzie.
std::optional<Extras> fetch_extras(const Way& w, int64_t now, int tmo) {
  if (!w.open) return {}; const auto &url = w.url, &query = w.query, &header = w.header; Extras e;
  auto p = http_get(url + "/api/v2/properties/iob,cob,basal,pump,sage,cage,iage" + (query.empty() ? "" : "?" + query.substr(1)), header, tmo); if (p.code == 0) return {}; if (p.code == 200) e = parse_properties(p.body);
  auto t = http_get(url + "/api/v1/treatments.json?find%5Binsulin%5D%5B%24gt%5D=0&count=1" + query, header, tmo); if (t.code == 200) parse_last_dose(t.body, e); if (!t.code) return e;
  auto m = http_get(url + "/api/v1/treatments.json?find%5Bcarbs%5D%5B%24gt%5D=0&count=12" + query, header, tmo); if (m.code == 200) parse_carbs(m.body, now, e); return e;
}
FetchResult fetch(const std::string& url, std::string_view secret, int64_t since, int tmo) {
  Way w; auto r = fetch_glucose(url, secret, since, tmo, w); if (auto e = fetch_extras(w, r.server_ms ? r.server_ms : utc_now_ms(), tmo / 2)) r.extras = *e; return r;
}
