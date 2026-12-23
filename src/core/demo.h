// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/fetch_types.h"
#include <string>
// Date inventate pentru --demo: steady, falling, low, very_low, high, old
bool is_demo_name(const std::string&);
FetchResult demo_fetch(const std::string& name, int64_t start_ms, int64_t since_ms, int64_t now_ms);
