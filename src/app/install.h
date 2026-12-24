// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/runtime.h"
#include <filesystem>
#include <optional>
#include <string>
#include <string_view>
#include <windows.h>
// Instalarea și dezinstalarea, numai pentru omul acesta: niciun drept de administrator, nimic în afara profilului lui.
struct InstallPlan { std::filesystem::path dir, desktop, menu; std::wstring reg; bool autostart = false; };  // desktop, menu: dosarele unde se pun scurtăturile; gol: fără. reg: cheia din HKCU; gol: fără
InstallPlan install_plan(); std::filesystem::path installed_app(const std::wstring& reg);  // gol: nu e instalat
struct Payload { std::string_view app, guard; };
bool install(const InstallPlan&, const Payload&, std::wstring& why); bool uninstall(const InstallPlan&);  // uninstall nu atinge datele
bool make_shortcut(const std::filesystem::path& lnk, const std::filesystem::path& target);
bool close_files(DWORD only_process = 0);  // roagă ferestrele Fișiere să se închidă; true: mai e vreuna
bool ask_to_close(int wait_ms); bool still_running();  // roagă programul pornit să se închidă frumos, ca Windows să revină cum era
bool starts_with_windows(); void start_with_windows(bool on, const std::wstring& exe);
void wipe_everything(const RunOptions&);  // fișierele, cheile și pornirea odată cu Windows
UINT close_message(); int run_uninstaller(const RunOptions&);
extern const wchar_t kRunKey[]; extern const wchar_t kUninstallKey[];
