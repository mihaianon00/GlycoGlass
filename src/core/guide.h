// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
#include <vector>
// „Ghid”: întrebări și răspunsuri despre program, pe înțelesul oricui. „Despre”: ce este, ce face, ce nu poate, licența. Textele stau pe laptop; nimic nu spune doze.
enum class GuidePlace { None, Settings, Setup, Connect, Data, Alarms, HelpSetup, Themes, ThemeSettings, Backs, Hud, Bar, Launcher, ToWindows, Tips, Issues }; inline constexpr int kGuidePlaces = 16;  // unde te duce „Arată-mi”
struct GuideCard { int group; const wchar_t *ask, *say; GuidePlace place = GuidePlace::None; };  // rândurile care încep cu „1. ” se desenează ca pași
inline constexpr int kGuideGroups = 8; const std::vector<GuideCard>& guide_cards(); const wchar_t* guide_group(int);
std::vector<int> guide_find(const std::string& question);  // cele mai potrivite întâi; gol: nimic
struct AboutLine { const wchar_t *head, *line; }; const std::vector<AboutLine>& about_does(); const std::vector<AboutLine>& about_limits(); const std::vector<AboutLine>& about_rights();
inline constexpr char kHomePage[] = "https://github.com/mihaianon00/GlycoGlass", kIssuesPage[] = "https://github.com/mihaianon00/GlycoGlass/issues", kLicencePage[] = "https://github.com/mihaianon00/GlycoGlass/blob/main/LICENSE", kPrivacyPage[] = "https://github.com/mihaianon00/GlycoGlass/blob/main/CONFIDENTIALITATE.md";
