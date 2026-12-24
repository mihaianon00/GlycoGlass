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
// O alarmă de glicemie mică la care nu răspunde nimeni: după câteva minute pleacă mesajul, apoi încă de două ori la un sfert de oră.
// „A trecut” pleacă numai după ce a ajuns o chemare și numai când a trecut cu adevărat: alarma stinsă, valori proaspete peste prag,
// măsurate de două ori, la cel puțin 4 minute una de alta. Până atunci e același episod, deci tot cel mult trei chemări.
struct HelpSight { AlarmState alarm; std::optional<int> mgdl; int64_t measured_ms = 0; Freshness fresh = Freshness::Stale; };  // mgdl: lipsește când valoarea are peste 15 minute
HelpSight help_sight(const Snapshot&, int64_t now_ms);
class HelpWatch {
 public:
  enum class Act { None, Send, Clear };
  Act step(const HelpSight&, const Settings&, int64_t tick_ms);  // tick_ms: cronometru, nu ceas; ora schimbată nu are voie să trimită sau să oprească mesaje
  void answer(bool arrived, int64_t tick_ms);                    // ce s-a ales de ultimul mesaj cerut; dacă nu a ajuns, încercăm din nou după 1..5 minute
  int sent() const { return times_; }
 private:
  int64_t since_ = 0, last_ = 0, seen_ = 0, asked_ = 0, again_ = 0, well_from_ = 0; int times_ = 0, fails_ = 0; bool owed_ = false, over_ = false; Act flying_ = Act::None;
};
