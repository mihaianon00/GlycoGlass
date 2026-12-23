// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <string>
#include <vector>
// Citit cu voce, cu vocile care vin cu Windows, pe laptop: textul nu pleacă nicăieri.
bool can_speak(); std::vector<uint8_t> speech_wave(const std::wstring&); void speak(const std::wstring&); void stop_speaking();  // can_speak: există o voce în limba aleasă
