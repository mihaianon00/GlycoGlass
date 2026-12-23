// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <filesystem>
#include <string>
// Româna sau engleza. Se hotărăște o singură dată, înainte de orice text; la schimbare programul se repornește singur, în câteva secunde.
bool speak_english();
inline const wchar_t* T(const wchar_t* ro, const wchar_t* en) { return speak_english() ? en : ro; }
bool save_language(const std::filesystem::path& dir, bool english);  // „limba.txt” din dosarul cu date
bool guess_english(const std::wstring& ui, const std::wstring& region);  // când omul nu a ales încă: româna dacă Windows sau regiunea sunt românești
std::wstring fill(const wchar_t* pattern, const std::wstring& what);  // „acum {}” / „{} ago”
inline wchar_t decimal_sign() { return speak_english() ? L'.' : L','; } inline wchar_t thousand_sign() { return speak_english() ? L',' : L'.'; }
