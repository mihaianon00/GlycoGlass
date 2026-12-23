// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <filesystem>
#include <string>
#include <windows.h>
// Opțiuni comune celor două programe. În demo, setările și canalul sunt separate de cele adevărate.
struct RunOptions { std::string demo; std::filesystem::path dir; bool silent = false, alone = false, first = false, edit = false, taskbar = false, system = false; std::string screen; bool mock() const { return !demo.empty() && !system; } };  // mock: și bateria, muzica, textele copiate sunt inventate
inline constexpr wchar_t kAppWindow[] = L"DL-app";  // fereastra ascunsă a lui app.exe; titlul e „demo” în demo
RunOptions read_options();
std::wstring pipe_for(const RunOptions&);
enum class Part { Guard, App };
HANDLE claim(Part, const RunOptions&);          // nullptr = rulează deja
bool running(Part, const RunOptions&);
bool launch(Part, const RunOptions&);           // din același folder, cu aceleași opțiuni
int64_t utc_now_ms();
