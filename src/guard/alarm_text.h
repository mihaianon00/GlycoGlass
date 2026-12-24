// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/protocol.h"
#include "core/settings.h"
#include "guard/sound.h"
#include <string>
#include <vector>
struct CardButton { std::wstring text; Command::Kind cmd; bool primary; };
struct CardText {
  enum Kind { Hidden, Pill, Card, LowCard } kind = Hidden;
  std::wstring value, title, detail, note; int active_step = 0, level = 0; std::vector<CardButton> buttons; bool red = false;
  bool operator==(const CardText& o) const { return kind == o.kind && value == o.value && title == o.title && detail == o.detail && note == o.note && active_step == o.active_step && level == o.level && red == o.red && buttons.size() == o.buttons.size(); }
};
struct CarbWords { std::wstring take, how, took; }; CarbWords carb_words(const Settings&);  // cantitatea o stabilește omul cu medicul; noi nu o ghicim
CardText card_text(const Snapshot&, const Settings&, SoundResult, int64_t now_ms);
