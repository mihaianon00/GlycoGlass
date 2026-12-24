// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
#include <cstdint>
#include <span>
#include <string>
#include <vector>
// Fundalurile noastre: fâșii de mătase luminoasă, din mii de linii fine, plus satul de iarnă. Toate făcute din calcule, nicio imagine luată din altă parte.
struct Backdrop { const char* id; const wchar_t* name; };
std::span<const Backdrop> backdrops(); const Backdrop* find_backdrop(const std::string& id);
std::string backdrop_for(const Settings&, const std::string& theme); std::string wall_key(const Settings&, const std::string& theme, RectI screen = {0, 0, 1536, 960});  // wall_key: și dacă e scris numele pe el; se schimbă = se desenează din nou
std::vector<uint32_t> draw_wall(const std::string& key, int w, int h); std::string key_backdrop(const std::string& key);
  // cel ales de om sau cel al temei; gol = rămâne cel din Windows
std::vector<uint32_t> draw_backdrop(const std::string& id, int w, int h);  // BGRA opac
