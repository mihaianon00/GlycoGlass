// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/iris.h"
#include "ui/panel.h"
// Iris, asistenta temei Flori: cartonașe cu întrebări și răspunsuri.
inline constexpr float kIrisW = 820, kIrisH = 640;
struct IrisPanel { int card = 0; bool unknown = false, voice = false; std::wstring name; std::string question; std::function<void()> refresh, close, assistant; std::function<void(const std::wstring&)> speak; };
std::wstring iris_answer(const IrisPanel&); void build_iris(Ui&, IrisPanel&); void draw_iris(Canvas&, Pt, float s);
