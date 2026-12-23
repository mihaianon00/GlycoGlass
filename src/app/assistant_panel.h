// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/assistant.h"
#include "ui/panel.h"
struct AskPanel { std::vector<ChatLine> lines; std::string question; bool waiting = false, setup = false, has_key = false, child = false; float scroll = 0, tall = 0; std::function<void(AskBy)> ask; std::function<void(std::function<void(AssistantSettings&)>)> change; std::function<void(const std::string&)> key; std::function<void()> refresh, close; };  // tall: cât ocupă discuția
inline constexpr float kAskW = 600, kAskH = 700; void build_ask(Ui&, const AssistantSettings&, AskPanel&);
