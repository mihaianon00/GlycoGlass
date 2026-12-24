// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/fetch_types.h"
#include <string>
#include <string_view>

std::string sha1_hex(std::string_view);
std::string normalize_url(std::string_view);  // taie spații, „/” final, „?...”; https:// oriunde, http:// numai pentru localhost
struct Way { std::string url, query, header; bool open = false; };  // drumul care a mers pentru glicemie: același și pentru restul
FetchResult fetch_glucose(const std::string& url, std::string_view secret, int64_t since_ms, int timeout_ms, Way&);
std::optional<Extras> fetch_extras(const Way&, int64_t now_ms, int timeout_ms);  // insulină activă, carbohidrați, vârste; gol = serverul nu a răspuns
FetchResult fetch(const std::string& url, std::string_view secret, int64_t since_ms, int timeout_ms = 10'000);  // amândouă, una după alta: numai pentru proba din setări
Extras parse_properties(std::string_view json);
void parse_carbs(std::string_view, int64_t now, Extras&);
void parse_last_dose(std::string_view json, Extras&);
