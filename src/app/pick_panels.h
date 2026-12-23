// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/launch_model.h"
#include "core/settings.h"
#include "ui/panel.h"
// Două liste făcute de om: grupurile în care intră repede și jocurile pornite din „Pornește jocul”.
struct GroupsPanel { std::string name, link; std::wstring note; std::function<void(const std::string& link)> open; std::function<void(std::function<void(Settings&)>)> change; std::function<void()> refresh, close; };
inline constexpr float kGroupsW = 620, kGroupsH = 640; void build_groups(Ui&, const Settings&, GroupsPanel&);
struct GamesPanel { const std::vector<LaunchApp>* apps = nullptr; int page = 0; std::function<void(std::function<void(Settings&)>)> change; std::function<void()> refresh, other, play, close; };
inline constexpr float kGamesW = 760, kGamesH = 610; inline constexpr int kGamesPerPage = 30; void build_games(Ui&, const Settings&, GamesPanel&);
bool like_a_game(const LaunchApp&); std::vector<LaunchApp> games_first(std::vector<LaunchApp>);  // magazinele și jocurile întâi, restul după nume
