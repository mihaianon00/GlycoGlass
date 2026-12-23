// SPDX-License-Identifier: GPL-3.0-only
#include "core/language.h"
#include "core/app_name.h"
#include <windows.h>
#include <shellapi.h>
#include <shlobj_core.h>
#include <fstream>
namespace fs = std::filesystem;
static constexpr wchar_t kFile[] = L"limba.txt";
bool guess_english(const std::wstring& ui, const std::wstring& region) { return !ui.starts_with(L"ro") && !region.ends_with(L"-RO"); }
static int asked(const std::wstring& v) { return v == L"en" ? 1 : v == L"ro" ? 0 : -1; }
static bool decide() {
  wchar_t e[8]; if (DWORD n = GetEnvironmentVariableW(L"DL_LANG", e, 8); n && n < 8) if (int a = asked(e); a >= 0) return a;  // pentru probe
  fs::path dir; bool demo = false; int n = 0, said = -1; if (LPWSTR* v = CommandLineToArgvW(GetCommandLineW(), &n)) { for (int i = 1; i + 1 < n; ++i) { std::wstring s = v[i]; if (s == L"--limba") said = asked(v[i + 1]); else if (s == L"--dir") dir = v[i + 1]; else if (s == L"--demo") demo = true; } LocalFree(v); } if (said >= 0) return said;
  std::error_code x; if (dir.empty()) { PWSTR p = nullptr; if (demo) dir = fs::temp_directory_path(x) / (std::wstring(kStoreName) + L"-demo"); else if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p))) dir = fs::path(p) / kStoreName; CoTaskMemFree(p); }
  { std::ifstream f(dir / L"limba.txt", std::ios::binary); std::string t; if (f >> t) if (int a = asked(std::wstring(t.begin(), t.end())); a >= 0) return a; }
  if (fs::exists(dir / L"settings.json", x)) return false;  // cine îl folosea dinainte rămâne pe română
  wchar_t ui[LOCALE_NAME_MAX_LENGTH] = L"", region[LOCALE_NAME_MAX_LENGTH] = L""; LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT), ui, LOCALE_NAME_MAX_LENGTH, 0); GetUserDefaultLocaleName(region, LOCALE_NAME_MAX_LENGTH); return guess_english(ui, region);
}
bool speak_english() { static const bool v = decide(); return v; }
bool save_language(const fs::path& dir, bool en) { std::error_code e; fs::create_directories(dir, e); std::ofstream f(dir / kFile, std::ios::binary | std::ios::trunc); f << (en ? "en" : "ro"); return bool(f.flush()); }
std::wstring fill(const wchar_t* p, const std::wstring& w) { std::wstring s = p; if (auto at = s.find(L"{}"); at != s.npos) s.replace(at, 2, w); return s; }
