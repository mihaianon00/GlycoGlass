// SPDX-License-Identifier: GPL-3.0-only
#include "guard/help_send.h"
#include "core/json.h"
#include "guard/http.h"
#include "guard/secrets.h"
#include <bcrypt.h>
#include <cmath>
#include <fstream>
static std::string json(const js::JsonObject& o) { return js::text(o); }
static Reply post(const std::string& url, const std::string& extra, const std::string& body) { return http_send(L"POST", url, "Content-Type: application/json; charset=utf-8" + (extra.empty() ? "" : "\r\n" + extra), body, 12'000); }
HelpResult send_help(const Settings& s, const Snapshot& snap, HelpWhy why, int64_t now, int tries, const HelpPlaces& at) {
  if (!help_ready(s)) return HelpResult::NotSet; auto t = help_text(snap, s, why, now); auto& h = s.help; std::string url, extra; js::JsonObject o; bool urgent = why == HelpWhy::Button || why == HelpWhy::NoAnswer;
  if (h.by == HelpBy::Ntfy) { url = h.server; while (!url.empty() && url.back() == '/') url.pop_back(); o.Insert(L"topic", js::s(h.topic)); o.Insert(L"title", js::s(t.title)); o.Insert(L"message", js::s(t.body)); o.Insert(L"priority", js::n(urgent ? 5 : 3)); js::JsonArray a; a.Append(js::s(urgent ? "sos" : "white_check_mark")); o.Insert(L"tags", a); }
  else if (h.by == HelpBy::Telegram) { auto k = load_secret(kTelegramSlot); if (!k) return HelpResult::NotSet; url = at.telegram + "/bot" + *k + "/sendMessage"; o.Insert(L"chat_id", js::s(h.chat)); o.Insert(L"text", js::s(t.title + "\n" + t.body)); SecureZeroMemory(k->data(), k->size()); }
  else { url = h.hook; if (auto k = load_secret(kHookSlot); k && k->find_first_of("\r\n") == k->npos) { extra = "Authorization: Bearer " + *k; SecureZeroMemory(k->data(), k->size()); } o.Insert(L"title", js::s(t.title)); o.Insert(L"text", js::s(t.body)); o.Insert(L"phone", js::s(phone_digits(help_phone(s)))); o.Insert(L"urgent", js::b(urgent)); }
  if (!safe_address(url)) return HelpResult::NotSet; auto body = json(o); HelpResult r = HelpResult::NoNet; for (int i = 0; i < tries; ++i) { if (i) Sleep(i * 2500); auto q = post(url, extra, body); if (q.code >= 200 && q.code < 300) { r = HelpResult::Sent; break; } if (q.code >= 400 && q.code < 500 && q.code != 429) { r = HelpResult::Refused; break; } if (q.code == 0) http_other_way(); r = q.code ? HelpResult::Refused : HelpResult::NoNet; } SecureZeroMemory(url.data(), url.size()); SecureZeroMemory(extra.data(), extra.size()); return r;
}
std::string new_topic() { static constexpr char k[] = "abcdefghjkmnpqrstuvwxyz23456789"; BYTE b[24]{}; if (BCryptGenRandom(nullptr, b, sizeof b, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0) return {}; std::string r = "glyco-"; for (auto x : b) r += k[x % (sizeof k - 1)]; return r; }
std::string topic_link(const HelpSettings& h) { auto s = h.server; while (!s.empty() && s.back() == '/') s.pop_back(); return s + "/" + h.topic; }
std::optional<Chat> find_chat(const std::string& token, const HelpPlaces& at) {
  auto q = http_get(at.telegram + "/bot" + token + "/getUpdates?limit=20", "", 12'000); if (q.code != 200) return {}; auto o = js::object(q.body); if (!o) return {}; auto a = js::arr(*o, L"result"); if (!a) return {}; std::optional<Chat> r;
  for (auto const& v : *a) if (v.ValueType() == js::JsonValueType::Object) if (auto m = js::obj(v.GetObject(), L"message")) if (auto c = js::obj(*m, L"chat")) if (auto id = js::num(*c, L"id"); id && std::fabs(*id) < 9e15) { Chat who{std::format("{}", int64_t(*id)), js::str(*c, L"first_name").value_or("")}; if (auto n = js::str(*c, L"last_name")) who.name += " " + *n; if (auto n = js::str(*c, L"title"); n && who.name.empty()) who.name = *n; r = std::move(who); } return r;
}
void save_help(const std::filesystem::path& d, const HelpLog& l) { std::ofstream(d / L"ajutor.txt", std::ios::binary | std::ios::trunc) << l.at << ' ' << int(l.why) << ' ' << int(l.result) << '\n'; }
std::optional<HelpLog> last_help(const std::filesystem::path& d) { std::ifstream f(d / L"ajutor.txt", std::ios::binary); HelpLog l; int w = 0, r = 0; if (!(f >> l.at >> w >> r) || w < 0 || w > 3 || r < 0 || r > 3 || l.at <= 0) return {}; l.why = HelpWhy(w); l.result = HelpResult(r); return l; }
