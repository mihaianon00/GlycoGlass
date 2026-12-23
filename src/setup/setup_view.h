// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ui/panel.h"
// Fereastra instalatorului, fără fereastră Windows, ca să poată fi probată.
inline constexpr float kInstW = 640, kInstH = 470;
struct SetupView { enum Step { Ask, Busy, CloseIt, Failed, Done, RemoveAsk, Removed } step = Ask; bool update = false, desktop = true, autostart = false, data = false;  // data: dezinstalarea șterge și datele
  std::wstring why, where; std::function<void()> go, start, quit, refresh; std::function<void(bool english)> language; };
void build_setup(Ui&, SetupView&);
int setup_window(SetupView&, const wchar_t* title, std::function<SetupView::Step()> work);  // fereastra adevărată; work rulează pe alt fir și spune ce urmează. 0: a mers până la capăt
