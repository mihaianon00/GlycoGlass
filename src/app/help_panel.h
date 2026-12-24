// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/live.h"
#include "app/pieces.h"
#include "guard/help_send.h"
#include "ui/panel.h"
// „Ajutor”, același în toate temele: mesaj către îngrijitor, telefon, 112. La copii vorbește cu copilul.
struct HelpState { enum Step { Idle, Counting, Sending, Done } step = Idle; int left = 0; HelpResult result = HelpResult::NotSet; int64_t at = 0; bool noisy = false; };
struct HelpActions { std::function<void()> send, stop, setup, chat, phone, emergency, noise, close; };
inline constexpr float kHelpW = 680, kHelpH = 566; void build_help(Ui&, const Snapshot&, const Settings&, Look, const HelpState&, std::optional<HelpLog> last, int64_t now, const HelpActions&);
struct HelpSetup { std::function<void(std::function<void(HelpSettings&)>)> change; std::function<void(const std::string&)> key; std::function<void()> find, test, close; bool has_key = false; std::wstring note; std::function<void(const wchar_t*)> web; std::function<void(const std::wstring&)> copy; bool copied = false; };
inline constexpr wchar_t kNtfyAndroid[] = L"https://play.google.com/store/apps/details?id=io.heckel.ntfy", kNtfyIos[] = L"https://apps.apple.com/app/ntfy/id1625396347"; std::wstring ntfy_invite(const HelpSettings&);  // paginile aplicației ntfy; invitația e un text pe care omul îl trimite el
inline constexpr float kSetupW = 760, kSetupH = 704; void build_help_setup(Ui&, const Settings&, const HelpSetup&);
std::wstring chat_uri(const Settings&, const HelpText&), call_uri(const std::string& phone);  // WhatsApp cu mesajul gata scris; telefonul prin Phone Link
void draw_qr(Canvas&, RectF, const std::string& text);
