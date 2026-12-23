// SPDX-License-Identifier: GPL-3.0-only
#include "core/files_model.h"
#include "core/language.h"
#include "core/launch_model.h"
#include "core/strings_ro.h"
#include <windows.h>
#include <algorithm>
#include <cwctype>
#include <format>
namespace fs = std::filesystem;
static std::wstring ext_of(const std::wstring& n) { auto d = n.rfind(L'.'); if (d == n.npos || !d || n.size() - d > 12) return {}; auto e = n.substr(d + 1); for (auto& c : e) c = wchar_t(std::towlower(c)); return e; }
FileKind kind_of(const std::wstring& n, bool dir) {
  if (dir) return FileKind::Folder; auto e = ext_of(n); auto in = [&](std::initializer_list<const wchar_t*> v) { return std::any_of(v.begin(), v.end(), [&](auto x) { return e == x; }); };
  if (in({L"jpg", L"jpeg", L"png", L"gif", L"bmp", L"webp", L"heic", L"tif", L"tiff", L"svg", L"ico", L"raw", L"cr2", L"nef", L"dng", L"avif"})) return FileKind::Image; if (in({L"mp4", L"mkv", L"mov", L"avi", L"webm", L"wmv", L"m4v", L"braw"})) return FileKind::Video; if (in({L"mp3", L"wav", L"flac", L"m4a", L"ogg", L"aac", L"wma", L"opus"})) return FileKind::Audio;
  if (in({L"txt", L"md", L"log", L"json", L"xml", L"ini", L"csv", L"yml", L"yaml", L"html", L"htm", L"css", L"js", L"ts", L"py", L"cpp", L"c", L"h", L"cs", L"java", L"ps1", L"sh"})) return FileKind::Text; if (e == L"pdf") return FileKind::Pdf; if (in({L"doc", L"docx", L"odt", L"rtf", L"pages"})) return FileKind::Doc; if (in({L"xls", L"xlsx", L"ods", L"xlsm"})) return FileKind::Sheet; if (in({L"ppt", L"pptx", L"odp", L"key"})) return FileKind::Slides;
  if (in({L"zip", L"rar", L"7z", L"tar", L"gz", L"xz", L"iso", L"cab"})) return FileKind::Archive; if (in({L"exe", L"msi", L"bat", L"cmd", L"lnk", L"url", L"appx", L"msix"})) return FileKind::App; return FileKind::Other;
}
std::wstring kind_text(const FileEntry& f) { if (f.kind != FileKind::Other) return ro::kKinds[int(f.kind)]; auto e = ext_of(f.name); for (auto& c : e) c = wchar_t(std::towupper(c)); return e.empty() ? ro::kFileWord : std::wstring(ro::kFileWord) + L" " + e; }
std::optional<std::vector<FileEntry>> read_folder(const fs::path& p, bool hidden) {
  std::vector<FileEntry> v; auto q = p / L"*"; auto s = q.wstring(); if (s.size() > 240 && !s.starts_with(L"\\\\")) s = L"\\\\?\\" + s; WIN32_FIND_DATAW d; HANDLE h = FindFirstFileExW(s.c_str(), FindExInfoBasic, &d, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH); if (h == INVALID_HANDLE_VALUE) { if (GetLastError() == ERROR_FILE_NOT_FOUND) return v; return {}; }
  do { std::wstring n = d.cFileName; if (n == L"." || n == L"..") continue; FileEntry e; e.hidden = (d.dwFileAttributes & (FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0; if (e.hidden && !hidden) continue; e.name = n; e.path = p / n; e.dir = (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0; e.size = e.dir ? 0 : uint64_t(d.nFileSizeHigh) << 32 | d.nFileSizeLow; e.ms = int64_t((uint64_t(d.ftLastWriteTime.dwHighDateTime) << 32 | d.ftLastWriteTime.dwLowDateTime) / 10'000) - 11'644'473'600'000; e.kind = kind_of(n, e.dir); v.push_back(std::move(e)); } while (FindNextFileW(h, &d) && v.size() < 100'000); FindClose(h); return v;
}
void sort_files(std::vector<FileEntry>& v, FileSort by, bool down) {
  auto name = [](const FileEntry& a, const FileEntry& b) { return CompareStringEx(L"ro-RO", LINGUISTIC_IGNORECASE | SORT_DIGITSASNUMBERS, a.name.c_str(), -1, b.name.c_str(), -1, nullptr, nullptr, 0) - CSTR_EQUAL; };
  std::stable_sort(v.begin(), v.end(), [&](const FileEntry& a, const FileEntry& b) { if (a.dir != b.dir) return a.dir; int c = 0; if (by == FileSort::Size) c = a.size < b.size ? -1 : a.size > b.size; else if (by == FileSort::Date) c = a.ms < b.ms ? -1 : a.ms > b.ms; else if (by == FileSort::Kind) c = kind_text(a).compare(kind_text(b)); if (!c) { int n = name(a, b); return by == FileSort::Name && down ? n > 0 : n < 0; } return down ? c > 0 : c < 0; });
}
std::wstring size_text(uint64_t b) { const wchar_t* u[] = {L"B", L"KB", L"MB", L"GB", L"TB"}; double v = double(b); int i = 0; while (v >= 1000 && i < 4) { v /= 1024; ++i; } auto t = i == 0 || v >= 99.95 ? std::format(L"{:.0f}", v) : std::format(L"{:.1f}", v); std::replace(t.begin(), t.end(), L'.', decimal_sign()); if (t.ends_with(L",0") || t.ends_with(L".0")) t.resize(t.size() - 2); return t + L" " + u[i]; }
static SYSTEMTIME local(int64_t ms) { uint64_t t = uint64_t(ms + 11'644'473'600'000) * 10'000; FILETIME f{DWORD(t), DWORD(t >> 32)}; SYSTEMTIME u{}, l{}; FileTimeToSystemTime(&f, &u); SystemTimeToTzSpecificLocalTime(nullptr, &u, &l); return l; }
std::wstring when_text(int64_t ms, int64_t now) { if (ms <= 0) return L""; auto a = local(ms), n = local(now), y = local(now - 86'400'000); auto same = [](auto& p, auto& q) { return p.wDay == q.wDay && p.wMonth == q.wMonth && p.wYear == q.wYear; }; auto hm = std::format(L"{}:{:02}", a.wHour, a.wMinute); if (same(a, n)) return std::format(L"{}, {}", ro::kTodayWord, hm); if (same(a, y)) return std::format(L"{}, {}", ro::kYesterday, hm); if (a.wMonth < 1 || a.wMonth > 12) return L""; return std::format(L"{} {} {}", a.wDay, ro::kMonths[a.wMonth - 1], a.wYear); }
bool good_name(const std::wstring& n) {
  if (n.empty() || n.size() > 240 || n.find_first_of(L"\\/:*?\"<>|") != n.npos || n.back() == L'.' || n.back() == L' ' || n.front() == L' ') return false; for (wchar_t c : n) if (c < 32) return false;
  auto s = n.substr(0, n.find(L'.')); for (auto& c : s) c = wchar_t(std::towupper(c)); for (auto x : {L"CON", L"PRN", L"AUX", L"NUL"}) if (s == x) return false; return !(s.size() == 4 && (s.starts_with(L"COM") || s.starts_with(L"LPT")) && std::iswdigit(s[3]));
}
std::wstring free_name(const fs::path& d, const std::wstring& base) { std::error_code e; if (!fs::exists(d / base, e)) return base; for (int i = 2; i < 1000; ++i) if (auto n = base + L" " + std::to_wstring(i); !fs::exists(d / n, e)) return n; return base; }
std::vector<Crumb> crumbs(const fs::path& p) { std::vector<Crumb> v; fs::path at; for (auto& x : p) { auto s = x.wstring(); if (s == L"\\" || s == L"/" || s.empty()) { if (!at.empty() && v.size() == 1) { at /= L"\\"; v[0].path = at; } continue; } at = at.empty() ? x : at / x; v.push_back({s, at}); } if (!v.empty() && v[0].name.size() == 2 && v[0].name[1] == L':') v[0].path = v[0].name + L"\\"; return v; }
void Picked::click(int i, bool ctrl, bool shift) { if (shift && anchor_ >= 0) { if (!ctrl) set_.clear(); for (int k = std::min(anchor_, i); k <= std::max(anchor_, i); ++k) set_.insert(k); last_ = i; return; } if (ctrl) { if (!set_.erase(i)) set_.insert(i); anchor_ = last_ = i; return; } only(i); }
void Trail::go(const fs::path& p) { if (at_ >= 0 && v_[size_t(at_)] == p) return; v_.resize(size_t(at_ + 1)); v_.push_back(p); if (v_.size() > 60) v_.erase(v_.begin()); at_ = int(v_.size()) - 1; }
