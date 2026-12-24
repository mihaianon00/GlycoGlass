// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
// Anunțul „Există o versiune nouă”. Oprit până când omul spune da; întreabă GitHub cel mult o dată pe zi și nu instalează nimic.
inline constexpr char kVersion[] = "0.9.9";
inline constexpr char kNewsAsk[] = "https://api.github.com/repos/mihaianon00/GlycoGlass/releases/latest", kNewsPage[] = "https://github.com/mihaianon00/GlycoGlass/releases/latest", kNewsFile[] = "https://github.com/mihaianon00/GlycoGlass/releases/latest/download/GlycoGlass-instalare.exe";  // scrise aici, niciodată luate din răspuns
struct NewsSettings { bool on = false, asked = false; int64_t next_ms = 0; bool operator==(const NewsSettings&) const = default; };  // asked: omul a răspuns, da sau nu; next_ms: de când avem voie să întrebăm iar
struct Release { std::string version; std::vector<std::wstring> points; };  // points: cel mult trei noutăți, text simplu
bool newer(const std::string& a, const std::string& than);  // orice nu e un număr de versiune nu e mai nou
std::optional<Release> read_release(const std::string& body, bool english);
bool news_due(const NewsSettings&, int64_t now);
inline constexpr int64_t kNewsDay = 24 * 3'600'000ll, kNewsLater = 3 * kNewsDay;
