// SPDX-License-Identifier: GPL-3.0-only
#include "core/assistant.h"
#include "core/format_ro.h"
#include "core/json.h"
#include "core/strings_ro.h"
#include <format>
static std::string escape(const std::string& s) { std::string r; for (unsigned char c : s) if ((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == '_' || c == '.') r += char(c); else r += std::format("%{:02X}", c); return r; }
std::string ask_page(AskBy by, const std::string& q, bool kid) {
  auto e = escape(q); std::string safe = kid ? "&safe=active" : "", hl = speak_english() ? "en" : "ro"; switch (by) { case AskBy::Google: return "https://www.google.com/search?udm=50&hl=" + hl + safe + (e.empty() ? "" : "&q=" + e); case AskBy::Duck: return "https://duck.ai/"; /* nu ia întrebarea din adresă; o punem în clipboard */ case AskBy::Search: return e.empty() ? "https://www.google.com/?hl=" + hl + safe : "https://www.google.com/search?hl=" + hl + safe + "&q=" + e; default: return {}; }
}
std::optional<ApiCall> api_call(const AssistantSettings& a, const std::string& key, const std::vector<ChatLine>& lines, bool child) {
  auto u = a.api; while (!u.empty() && u.back() == '/') u.pop_back(); if (a.model.empty() || lines.empty()) return {}; auto low = u; for (auto& c : low) if (c >= 'A' && c <= 'Z') c = char(c + 32); bool secure = low.starts_with("https://") && low.size() > 11, here = low.starts_with("http://") && local_address(low);  // numele întreg al gazdei: „localhost.alt-site.com” nu e laptopul
  if ((!secure && !here) || low.find_first_of(" \"<>@") != low.npos || key.find_first_of("\r\n") != key.npos) return {};
  bool claude = a.kind == ApiKind::Anthropic; ApiCall c; c.url = u + (claude ? low.ends_with("/v1") ? "/messages" : "/v1/messages" : "/chat/completions"); js::JsonObject o; js::JsonArray m; o.Insert(L"model", js::s(a.model)); if (claude) { o.Insert(L"system", js::s(child ? ro::kMomoRules : ro::kAskRules)); o.Insert(L"max_tokens", js::n(8000)); c.headers = "x-api-key: " + key + "\r\nanthropic-version: 2026-10-21"; } else { js::JsonObject s; s.Insert(L"role", js::s("system")); s.Insert(L"content", js::s(child ? ro::kMomoRules : ro::kAskRules)); m.Append(s); o.Insert(L"stream", js::b(false)); if (!key.empty()) c.headers = "Authorization: Bearer " + key; }
  size_t from = lines.size() > kChatKeep ? lines.size() - kChatKeep : 0; while (from < lines.size() && !lines[from].me) ++from; for (size_t i = from; i < lines.size(); ++i) { js::JsonObject q; q.Insert(L"role", js::s(lines[i].me ? "user" : "assistant")); q.Insert(L"content", js::s(lines[i].text)); m.Append(q); } o.Insert(L"messages", m); c.headers += (c.headers.empty() ? "" : "\r\n") + std::string("Content-Type: application/json"); c.body = js::text(o); return c;
}
ApiReply read_reply(ApiKind k, int code, const std::string& b) {
  auto why = [](const wchar_t* w) { return ApiReply{false, narrow(w)}; }; if (code <= 0) return why(ro::kAskNoNet); if (code == 401 || code == 403) return why(ro::kAskDenied); if (code == 429 || code == 529) return why(ro::kAskBusy); auto o = js::object(b); if (code != 200 || !o) return why(ro::kAskOdd); std::string t;
  if (k == ApiKind::Anthropic) { if (js::str(*o, L"stop_reason") == "refusal") return why(ro::kAskRefused); if (auto a = js::arr(*o, L"content")) for (auto const& v : *a) if (v.ValueType() == js::JsonValueType::Object && js::str(v.GetObject(), L"type") == "text") t += js::str(v.GetObject(), L"text").value_or(""); }
  else if (auto a = js::arr(*o, L"choices"); a && a->Size() && a->GetAt(0).ValueType() == js::JsonValueType::Object) if (auto m = js::obj(a->GetObjectAt(0), L"message")) { t = js::str(*m, L"content").value_or(""); if (t.empty() && js::str(*m, L"refusal")) return why(ro::kAskRefused); }
  if (auto e = t.find("</think>"); e != t.npos) t = t.substr(e + 8); while (!t.empty() && (unsigned char)t.front() <= ' ') t.erase(0, 1); while (!t.empty() && (unsigned char)t.back() <= ' ') t.pop_back(); return t.empty() ? why(ro::kAskOdd) : ApiReply{true, t};
}
