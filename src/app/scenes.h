// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ui/canvas.h"
#include <vector>
// Fundalurile pentru copii și pentru jucători, desenate de noi pe 1536 x 960, apoi întinse să umple.
std::vector<uint32_t> draw_sky(int w, int h);    // cer cu soare, curcubeu, baloane și dealuri
std::vector<uint32_t> draw_arena(int w, int h);  // negru, cu podea în perspectivă și lumini verzi și roz
