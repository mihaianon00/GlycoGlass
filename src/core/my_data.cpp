// SPDX-License-Identifier: GPL-3.0-only
#include "core/my_data.h"
#include <string_view>
namespace fs = std::filesystem;
const std::vector<DataFile>& data_files() {
  using enum DataKind; static const std::vector<DataFile> v{{L"istoric", Glucose}, {L"zi.txt", Glucose}, {L"settings.json", Settings}, {L"settings.tmp", Settings}, {L"limba.txt", Settings}, {L"mementouri.txt", Settings}, {L"copii", Settings}, {L"birou-windows.txt", Settings}, {L"recente.txt", Recent}, {L"programe.txt", Recent}, {L"fisiere.txt", Recent}, {L"raft.json", Recent}, {L"poze", Pictures}, {L"iconite", Pictures}, {L"fixate", Pictures}, {L"fundal", Pictures}, {L"proba.jpg", Pictures}, {L"ajutor.txt", Help}}; return v;
}
DataSize data_size(const fs::path& d, DataKind k) {
  DataSize s; std::error_code e; for (auto& f : data_files()) { if (f.kind != k) continue; auto p = d / f.name; if (fs::is_regular_file(p, e)) { s.bytes += fs::file_size(p, e); ++s.files; } else if (fs::is_directory(p, e)) for (auto& x : fs::recursive_directory_iterator(p, e)) if (x.is_regular_file(e)) { s.bytes += x.file_size(e); ++s.files; } } return s;
}
bool copy_data(const fs::path& d, const fs::path& to) {
  std::error_code e; fs::create_directories(to, e); if (e) return false; bool ok = true; for (auto& f : data_files()) { if (f.kind == DataKind::Pictures || !fs::exists(d / f.name, e)) continue; fs::copy(d / f.name, to / f.name, fs::copy_options::recursive | fs::copy_options::overwrite_existing, e); if (e) ok = false; } return ok;
}
static int wipe(const fs::path& d, bool all, DataKind k, bool wall = false) { std::error_code e; int left = 0; for (auto& f : data_files()) { if ((!all && f.kind != k) || (wall && std::wstring_view(f.name) == L"fundal")) continue; fs::remove_all(d / f.name, e); if (fs::exists(d / f.name, e)) ++left; } return left; }
int wipe_kind(const fs::path& d, DataKind k) { return wipe(d, false, k); }
int wipe_data(const fs::path& d, bool keep_wall) { int left = wipe(d, true, {}, keep_wall); std::error_code e; if (!left && fs::is_empty(d, e)) fs::remove(d, e); return left; }
