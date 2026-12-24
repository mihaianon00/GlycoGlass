// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/guide.h"
#include "ui/panel.h"
// „Ghid” și „Despre”, din stânga barei de sus. Amândouă merg fără internet.
inline constexpr float kGuideW = 880, kGuideH = 640, kAboutW = 880, kAboutH = 640, kGuideText = 460, kGuideRoom = 330;  // kGuideText, kGuideRoom: cât loc are un răspuns
struct GuidePanel { int card = 0; std::string question; std::function<void()> refresh, close, about; std::function<void(GuidePlace)> show; };
struct AboutPanel { int tab = 0; std::function<void()> refresh, close, guide, terms, data; std::function<void(const std::string&)> link; };
float draw_steps(Canvas&, const Theme&, const std::wstring&, RectF, bool draw = true);  // rândurile „1. ” ca pași numerotați; întoarce înălțimea
const wchar_t* guide_show_word(GuidePlace); void build_guide(Ui&, GuidePanel&); void build_about(Ui&, AboutPanel&);
