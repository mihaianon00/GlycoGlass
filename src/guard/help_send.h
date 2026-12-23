// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/help_note.h"
// Trimite mesajul de ajutor. Fiecare cale e aleasă de om; cheile stau în Credential Manager, nu în fișierul de setări.
enum class HelpResult { Sent, NotSet, Refused, NoNet }; inline constexpr const wchar_t *kTelegramSlot = L"telegram", *kHookSlot = L"ajutor";
struct HelpPlaces { std::string telegram = "https://api.telegram.org"; };  // în probe: un server de pe laptop
HelpResult send_help(const Settings&, const Snapshot&, HelpWhy, int64_t now, int tries = 3, const HelpPlaces& = {});  // durează; se cheamă de pe un fir al ei
std::string new_topic();  // nume lung, la întâmplare: cine îl știe poate citi mesajele, deci e ca o parolă
std::string topic_link(const HelpSettings&);  // ce scanează îngrijitorul
struct Chat { std::string id, name; }; std::optional<Chat> find_chat(const std::string& token, const HelpPlaces& = {});  // ultima persoană care a scris botului
struct HelpLog { int64_t at = 0; HelpWhy why = HelpWhy::Button; HelpResult result = HelpResult::NotSet; }; void save_help(const std::filesystem::path& dir, const HelpLog&); std::optional<HelpLog> last_help(const std::filesystem::path& dir);  // numai ora și rezultatul, fără cifre
