// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

enum class Trend { DoubleUp, SingleUp, FortyFiveUp, Flat, FortyFiveDown, SingleDown, DoubleDown, Unknown };
struct Reading { int64_t t_ms = 0; int mgdl = 0; Trend trend = Trend::Unknown; bool operator==(const Reading&) const = default; };

inline constexpr double kMgPerMmol = 18.0182;
inline constexpr int64_t kMinute = 60'000;

std::vector<Reading> parse_sgv(std::string_view json);   // sortat crescător, fără duplicate de timp
std::wstring format_value(int mgdl, bool mmol);          // 142 -> L"142" sau L"7,9"
