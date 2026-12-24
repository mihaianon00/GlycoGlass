// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/news.h"
#include "ui/panel.h"
// Cartonașul versiunii noi, sus în dreapta. Fără Release: întrebarea de la început, dacă omul vrea să afle.
inline constexpr float kNewsW = 440;
struct NewsActions { std::function<void()> get, more, later, yes, no, setup; };
float news_height(const Release*, const Theme&); void build_news(Ui&, const Release*, const NewsActions&);
