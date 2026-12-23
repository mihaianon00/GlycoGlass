// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/protocol.h"
#include "core/settings.h"
#include <string>
// Mesajul de ajutor: ce scrie în el și când pleacă singur. Nu dă sfaturi și nu cere nimic de la medicamente; spune ce știm și de când.
enum class HelpWhy { Button, NoAnswer, Test, Clear };
struct HelpText { std::string title, body; };
HelpText help_text(const Snapshot&, const Settings&, HelpWhy, int64_t now);
std::string help_contact(const Settings&), help_phone(const Settings&), help_place(const Settings&);  // ce lipsește se ia din setările copilului, iar locul din felul calculatorului
bool help_ready(const Settings&);  // se poate trimite singur: omul a fost de acord și a ales cum
std::string phone_digits(const std::string&);  // „0722 111 222” -> „40722111222”, cum cere WhatsApp
// O alarmă de glicemie mică la care nu răspunde nimeni: după câteva minute pleacă mesajul, apoi încă de două ori la un sfert de oră, apoi vestea că a trecut.
class HelpWatch { public: enum class Act { None, Send, Clear }; Act step(const AlarmState&, std::optional<int> fresh_mgdl, const Settings&, int64_t now); int sent() const { return times_; } private: int64_t since_ = 0, last_ = 0, seen_ = 0; int times_ = 0; };
