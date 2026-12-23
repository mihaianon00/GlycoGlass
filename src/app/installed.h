// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/launch_model.h"
#include <windows.h>
#include <string>
std::vector<LaunchApp> installed_apps();  // tot ce apare în meniul Start, cu ale noastre în față
std::vector<LaunchApp> desktop_apps(); bool on_desktop(const std::wstring& target);  // programele și scurtăturile puse de om pe birou; on_desktop: chiar un fișier de acolo
bool open_as_admin(const std::wstring& target);  // Windows întreabă omul înainte
enum class Power { Lock, Sleep, Restart, Shutdown, SignOut };
bool do_power(Power);  // programele deschise pot opri închiderea, ca să nu se piardă nimic nesalvat
inline constexpr wchar_t kOurFiles[] = L"dl:fisiere", kOurSettings[] = L"dl:setari";
inline constexpr ULONG_PTR kTellPin = 0x444C31, kTellUnpin = 0x444C32, kTellDrop = 0x444C33, kTellRecent = 0x444C34;  // lansatorul cere barei să fixeze sau să scoată un program: „nume\ntarget”
