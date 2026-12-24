// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <windows.h>
#include <functional>
#include <string>
#include <vector>
// Fișiere trase cu mouse-ul: primire și trimitere. Nu citim conținutul, numai locul lor.
struct DropEvents { std::function<bool(POINT)> over; std::function<void()> leave; std::function<void(POINT, std::vector<std::wstring>)> drop; bool copy = false; };  // over: acceptăm aici?; copy: mouse-ul arată „copiere”
void accept_drops(HWND, DropEvents); void stop_drops(HWND);
bool drag_out(HWND, const std::vector<std::wstring>& files);
