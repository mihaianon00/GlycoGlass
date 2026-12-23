// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/runtime.h"
#include <cstdint>
#include <string>
#include <vector>
// Fereastra noastră de fișiere, în procesul ei. Se adună în bară la același loc cu exploratorul din Windows.
int run_files(const RunOptions&, const std::wstring& at);
void round_window(std::vector<uint32_t>& px, int w, int h, int margin, float radius, float scale);  // colțuri rotunde și umbră în margine
