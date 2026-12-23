// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
#include <optional>
#include <string>
#include <vector>
// Asistentul: căile gratuite deschid o pagină web cu întrebarea scrisă de om; cu cheie proprie răspunde în panoul nostru. Glicemia nu pleacă niciodată de aici singură.
struct ChatLine { bool me = true; std::string text; }; inline constexpr size_t kChatKeep = 12;
std::string ask_page(AskBy, const std::string& question, bool child);  // adresa de deschis; goală pentru căile care nu folosesc browserul
struct ApiCall { std::string url, headers, body; }; std::optional<ApiCall> api_call(const AssistantSettings&, const std::string& key, const std::vector<ChatLine>&, bool child = false);  // gol: adresă nesigură sau model lipsă
struct ApiReply { bool ok = false; std::string text; }; ApiReply read_reply(ApiKind, int code, const std::string& body);  // text: răspunsul, sau de ce nu a mers
