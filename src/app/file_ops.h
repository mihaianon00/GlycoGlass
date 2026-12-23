// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/apps.h"
#include <windows.h>
#include <filesystem>
#include <string>
#include <vector>
// Ce schimbă ceva pe disc. Totul trece prin Windows: el întreabă la nume care se repetă și știe să anuleze.
using Paths = std::vector<std::wstring>;
bool to_bin(HWND, const Paths&);                                                     // în Coș, nu definitiv; dacă un disc nu are Coș, Windows întreabă înainte
bool transfer(HWND, const Paths&, const std::filesystem::path& dir, bool move);
bool rename_file(HWND, const std::filesystem::path&, const std::wstring& name);
bool make_folder(const std::filesystem::path&);
bool copy_files(HWND, const Paths&, bool cut); Paths pasted_files(HWND, bool& cut);  // prin clipboard, la fel ca în Windows
bool copy_words(HWND, const std::wstring&);
Picture thumbnail(const std::filesystem::path&, int px, bool any = false);           // miniatura adevărată; any: dacă nu are, iconița lui
bool same_disc(const std::filesystem::path&, const std::filesystem::path&);
