// SPDX-License-Identifier: GPL-3.0-only
#include "app/data_panel.h"
#include "core/files_model.h"
#include "core/format_ro.h"
#include "core/help_note.h"
#include "core/strings_ro.h"
#include <format>
static std::wstring host_of(const std::string& u) { auto a = u.find("://"); auto s = a == u.npos ? u : u.substr(a + 3); return wide(s.substr(0, s.find_first_of("/?:"))); }
std::vector<std::pair<std::wstring, std::wstring>> what_leaves(const Settings& s) {
  std::vector<std::pair<std::wstring, std::wstring>> v; v.push_back({ro::kLeaveNs, s.ns_url.empty() ? std::wstring(ro::kLeaveNsNone) : std::vformat(ro::kLeaveNsHow, std::make_wformat_args(static_cast<const std::wstring&>(host_of(s.ns_url))))});
  if (s.phone.on) v.push_back({ro::kLeavePhone, ro::kLeavePhoneHow}); auto& h = s.help; std::wstring by = h.by == HelpBy::Ntfy ? host_of(h.server) : h.by == HelpBy::Telegram ? std::wstring(L"Telegram") : h.by == HelpBy::Address ? host_of(h.hook) : std::wstring(); v.push_back({ro::kLeaveHelp, !help_ready(s) ? std::wstring(ro::kLeaveHelpNone) : std::vformat(h.automatic ? ro::kLeaveHelpAuto : ro::kLeaveHelpTap, std::make_wformat_args(by))});
  auto& a = s.assistant; const wchar_t* t = !a.on ? ro::kLeaveAskOff : a.by == AskBy::Key ? ro::kLeaveAskKey : a.by == AskBy::Page ? ro::kLeaveAskPage : ro::kLeaveAskWeb; std::wstring to = a.by == AskBy::Key ? host_of(a.api) : a.by == AskBy::Duck ? std::wstring(L"Duck.ai") : std::wstring(L"Google"); v.push_back({ro::kLeaveAsk, std::vformat(t, std::make_wformat_args(to))}); v.push_back({ro::kLeaveNews, s.news.on ? ro::kLeaveNewsOn : ro::kLeaveNewsOff}); v.push_back({ro::kLeaveElse, ro::kLeaveElseHow}); return v;
}
void build_data(Ui& u, const Settings& s, DataView& d) {
  auto soft = with_alpha(u.t.ink, .78f); const float L = 30, W = kDataW - 60; auto box = [&](RectF r) { u.c.fill(r, 14, with_alpha(u.t.ink, .075f)); u.c.stroke(r, 14, with_alpha(u.t.ink, .10f), 1); }; auto line = [&](float y) { u.c.line({L + 16, y}, {L + W - 16, y}, with_alpha(u.t.ink, .10f), 1); }; u.text(ro::kDataHead, {L, 18, 400, 34}, 22, 750); u.button({L + W - 100, 18, 100, 34}, ro::kDone, true, d.close); u.text(ro::kDataSub, {L, 52, W, 22}, 13.5f, 500, soft);
  float y = 88; u.text(ro::kDataHere, {L, y, W, 20}, 13.5f, 700, soft); y += 24; box({L, y, W, 34.f * kDataKinds}); for (int i = 0; i < kDataKinds; ++i) { if (i) line(y); u.text(ro::kDataNames[i], {L + 16, y, 230, 34}, 14, 650); u.text(ro::kDataWhat[i], {L + 246, y, W - 340, 34}, 13, 500, soft); u.text(d.size[i].bytes ? size_text(d.size[i].bytes) : std::wstring(ro::kDataNone), {L + W - 106, y, 90, 34}, 13.5f, 650, 0, Align::Right); y += 34; }
  y += 8; std::wstring keys; for (int i = 0; i < int(std::size(d.keys)); ++i) if (d.keys[i]) keys += (keys.empty() ? L"" : L", ") + std::wstring(ro::kDataKeys[i]); u.text(ro::kDataSafe + (keys.empty() ? std::wstring(ro::kDataNoKeys) : keys) + L".", {L, y, W, 20}, 13, 500, soft); y += 34;
  u.text(ro::kDataLeaves, {L, y, W, 20}, 13.5f, 700, soft); y += 24; constexpr float kRow = 40; auto v = what_leaves(s); box({L, y, W, kRow * float(v.size())}); for (size_t i = 0; i < v.size(); ++i) { if (i) line(y); u.text(v[i].first, {L + 16, y, 170, kRow}, 14, 650); u.c.text(v[i].second, {L + 190, y, W - 206, kRow}, {13, soft, 500, Align::Left, Align::Center, false, true}); y += kRow; } y += 12;
  if (d.asking) { bool all = d.asking == 2; RectF q{L, y, W, 58}; u.c.fill(q, 14, with_alpha(u.t.low, .14f)); u.c.stroke(q, 14, u.t.low, 1.4f); u.c.text(all ? ro::kWipeAllAsk : ro::kWipeHistoryAsk, {q.x + 16, q.y, W - 290, 58}, {13.5f, u.t.ink, 600, Align::Left, Align::Center, false, true}); u.button({q.x + W - 262, q.y + 12, 110, 34}, ro::kCancel, true, [&d] { d.asking = 0; d.refresh(); }); u.button({q.x + W - 142, q.y + 12, 126, 34}, all ? ro::kWipeAllYes : ro::kWipeYes, false, all ? d.forget_all : d.forget_history); return; }
  if (!d.note.empty()) u.text(d.note, {L, y + 40, W, 20}, 13, 600, u.t.ok); u.button({L, y, 200, 36}, ro::kDataCopy, false, d.copy); u.button({L + 212, y, 210, 36}, ro::kWipeHistory, false, [&d] { d.asking = 1; d.refresh(); }); u.button({L + W - 200, y, 200, 36}, ro::kWipeAll, false, [&d] { d.asking = 2; d.refresh(); });
}
