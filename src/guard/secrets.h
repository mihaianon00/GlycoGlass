// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <optional>
#include <string>
#include <string_view>
// Windows Credential Manager. „slot” permite testelor să nu atingă cheia adevărată.
bool save_secret(std::string_view, const wchar_t* slot = L"nightscout");
std::optional<std::string> load_secret(const wchar_t* slot = L"nightscout");
void delete_secret(const wchar_t* slot = L"nightscout");
