// SPDX-License-Identifier: GPL-3.0-only
#include "core/runtime.h"
#include <atomic>
#include "core/app_name.h"
#include "core/pipe_name.h"
#include <shellapi.h>
#include <shlobj.h>
#include <vector>
namespace fs = std::filesystem;
static std::atomic<int64_t> g_clock_off{0}; void set_clock_off(int64_t ms) { g_clock_off = ms; } int64_t utc_now_ms() { return laptop_now_ms() + g_clock_off; }
int64_t laptop_now_ms() { FILETIME f; GetSystemTimeAsFileTime(&f); return int64_t((uint64_t(f.dwHighDateTime) << 32 | f.dwLowDateTime) / 10'000) - 11'644'473'600'000; }
RunOptions read_options() {
  RunOptions o; int n = 0; LPWSTR* a = CommandLineToArgvW(GetCommandLineW(), &n);
  for (int i = 1; i < n; ++i) { std::wstring s = a[i]; if (s == L"--demo" && i + 1 < n) { for (auto c : std::wstring(a[++i])) o.demo += char(c); } else if (s == L"--dir" && i + 1 < n) o.dir = a[++i]; else if (s == L"--fara-sunet") o.silent = true; else if (s == L"--singur") o.alone = true; else if (s == L"--prima-pornire") o.first = true; else if (s == L"--editeaza") o.edit = true; else if (s == L"--ascunde-bara-windows") o.taskbar = true; else if (s == L"--sistem-real") o.system = true; else if (s == L"--fara-baterie") o.desktop = true; else if (s == L"--ecran" && i + 1 < n) for (auto c : std::wstring(a[++i])) o.screen += char(c); }
  LocalFree(a);
  if (o.dir.empty()) { PWSTR p = nullptr; if (o.demo.empty() && SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &p))) o.dir = fs::path(p) / kStoreName; else o.dir = fs::temp_directory_path() / (std::wstring(kStoreName) + L"-demo"); CoTaskMemFree(p); }
  return o;
}
static std::wstring suffix(const RunOptions& o) { return o.demo.empty() ? L"" : L"-demo"; }
std::wstring pipe_for(const RunOptions& o) { return pipe_name() + suffix(o); }
static std::wstring mutex_name(Part p, const RunOptions& o) { return std::wstring(L"Local\\") + kStoreName + (p == Part::Guard ? L"-guard" : L"-app") + suffix(o); }
HANDLE claim(Part p, const RunOptions& o) { HANDLE h = CreateMutexW(nullptr, FALSE, mutex_name(p, o).c_str()); if (h && GetLastError() == ERROR_ALREADY_EXISTS) { CloseHandle(h); return nullptr; } return h; }
bool running(Part p, const RunOptions& o) { HANDLE h = OpenMutexW(SYNCHRONIZE, FALSE, mutex_name(p, o).c_str()); if (h) CloseHandle(h); return h != nullptr; }
bool launch(Part p, const RunOptions& o) {
  wchar_t me[MAX_PATH]; GetModuleFileNameW(nullptr, me, MAX_PATH); auto exe = fs::path(me).parent_path() / (p == Part::Guard ? L"guard.exe" : L"app.exe"); if (!fs::exists(exe)) return false;
  std::wstring c = L"\"" + exe.wstring() + L"\" --dir \"" + o.dir.wstring() + L"\""; if (!o.demo.empty()) c += L" --demo " + std::wstring(o.demo.begin(), o.demo.end()); if (o.silent) c += L" --fara-sunet"; if (o.taskbar) c += L" --ascunde-bara-windows"; if (o.system) c += L" --sistem-real";
  STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{}; if (!CreateProcessW(exe.c_str(), c.data(), nullptr, nullptr, FALSE, 0, nullptr, exe.parent_path().c_str(), &si, &pi)) return false;
  CloseHandle(pi.hThread); CloseHandle(pi.hProcess); return true;
}
