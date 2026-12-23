// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/reading.h"
#include <string>
std::wstring minutes_text(int64_t ms);                 // „2 min”, „3 h”, „6 z 4 h”
std::wstring delta_text(int delta, bool mmol);         // „+4”, „−4”, „0”
std::wstring number_ro(double v, int decimals);        // 2.1 -> „2,1”; fără zerouri inutile
inline const wchar_t* unit_text(bool mmol) { return mmol ? L"mmol/L" : L"mg/dL"; }
std::wstring wide(const std::string& utf8); std::string narrow(const std::wstring&);
