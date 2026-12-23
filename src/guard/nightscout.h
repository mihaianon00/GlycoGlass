// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/fetch_types.h"
#include <string>
#include <string_view>

std::string normalize_url(std::string_view);  // taie spații, „/” final, „?...”; https:// oriunde, http:// numai pentru localhost
FetchResult fetch(const std::string& url, std::string_view secret, int64_t since_ms, int timeout_ms = 10'000);
Extras parse_properties(std::string_view json);
void parse_carbs(std::string_view, int64_t now, Extras&);
void parse_last_dose(std::string_view json, Extras&);
