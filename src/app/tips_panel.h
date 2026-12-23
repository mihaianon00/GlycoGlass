// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
#include "ui/panel.h"
// Setările mementourilor și cartonașul mic care apare pe ecran.
inline constexpr float kCarolW = 360, kCarolH = 104; void build_carol(Ui&, std::function<void()> stop, std::function<void()> never);  // cât cântă colindul pornit singur
inline constexpr float kTipsW = 660, kTipsH = 700, kTipW = 400, kTipH = 116;
struct TipsPanel { std::function<void(std::function<void(Settings&)>)> change; std::function<void()> try_one, close; std::string theme; };
std::wstring tip_when(Tip, const TipSettings&); void build_tips(Ui&, const Settings&, const TipsPanel&);
struct TipActions { std::function<void()> done, later, setup; }; void build_tip(Ui&, Tip, TipTone, const TipActions&); void draw_tip(Canvas&, Tip, Pt middle, float size, uint32_t);
