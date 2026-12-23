// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
// Fișiere trase cu mouse-ul: primire și trimitere. Nu citim conținutul, numai locul lor.
struct DropEvents { std::function<bool(POINT)> over; std::function<void()> leave; std::function<void(POINT, std::vector<std::wstring>)> drop; };  // over: acceptăm aici?
void accept_drops(HWND, DropEvents); void stop_drops(HWND);
bool drag_out(HWND, const std::vector<std::wstring>& files);
