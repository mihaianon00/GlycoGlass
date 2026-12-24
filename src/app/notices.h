// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>
// Notificările Windows, numai pentru afișare. Nu se salvează și nu pleacă nicăieri.
struct Notice { uint32_t id = 0; std::wstring app, aumid, title, text; int64_t ms = 0; bool operator==(const Notice&) const = default; };
using Notices = std::vector<Notice>;
inline constexpr size_t kMostNotices = 40;
std::optional<Notices> read_notices();  // cele mai noi primele; gol = Windows nu dă voie. Încet: de pe alt fir
void drop_notices(const std::vector<uint32_t>&);
std::string pack_notices(const std::optional<Notices>&); std::optional<Notices> unpack_notices(const std::string&);  // între ajutor și program, direct din memorie în memorie
constexpr bool notices_due(bool seen, bool changed, int64_t since_ms) { return seen && changed && since_ms >= 30'000; }  // seen: omul vede bara, centrul sau cadranul de pe birou
uint64_t notices_stamp();               // se schimbă când apare ceva nou; ieftin, nu citește nimic
std::map<std::wstring, int> count_by_app(const Notices&);
std::wstring badge_text(int);           // „9+” peste nouă
std::wstring notice_time(int64_t ms, int64_t now);
