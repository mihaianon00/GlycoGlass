// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <windows.h>
#include <filesystem>
#include <string>
#include "core/reading.h"
#include <initializer_list>
inline int64_t at(double min) { return int64_t(min * 60'000); }
inline std::vector<Reading> series(int64_t start_ms, int step_min, std::initializer_list<int> v) {
  std::vector<Reading> r; for (int x : v) { r.push_back({start_ms, x, Trend::Unknown}); start_ms += step_min * 60'000ll; } return r; }
inline void append(std::vector<Reading>& a, const std::vector<Reading>& b) { a.insert(a.end(), b.begin(), b.end()); }
inline std::vector<Reading> one(int v, double min) { return {{at(min), v, Trend::Unknown}}; }
struct TmpDir { std::filesystem::path p; TmpDir() { static int n = 0; p = std::filesystem::temp_directory_path() / ("dl_dir_" + std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount64()) + "_" + std::to_string(n++)); std::filesystem::create_directories(p); } ~TmpDir() { std::error_code e; std::filesystem::remove_all(p, e); } TmpDir(const TmpDir&) = delete; };  // dosar de probă, șters la sfârșit
