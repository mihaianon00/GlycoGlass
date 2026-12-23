// SPDX-License-Identifier: GPL-3.0-only
#include "app/installed.h"
#include "core/desk_model.h"
#include "core/files_model.h"
#include "core/strings_ro.h"
#include <filesystem>
#include <powrprof.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <winrt/base.h>
#pragma comment(lib, "powrprof")
using winrt::com_ptr;
static std::vector<std::filesystem::path> desktops() { std::vector<std::filesystem::path> v; for (auto* id : {&FOLDERID_Desktop, &FOLDERID_PublicDesktop}) { PWSTR p = nullptr; if (SUCCEEDED(SHGetKnownFolderPath(*id, 0, nullptr, &p))) v.push_back(p); CoTaskMemFree(p); } return v; }
std::vector<LaunchApp> desktop_apps() { std::vector<LaunchApp> v; for (auto& d : desktops()) if (auto f = read_folder(d)) for (auto& e : *f) { auto t = e.path.wstring(); if (desk_group(t, e.dir) == DeskGroup::App) v.push_back({e.path.stem().wstring(), t, category_of(e.path.stem().wstring(), t)}); } return v; }
bool on_desktop(const std::wstring& t) { std::filesystem::path p(t); std::error_code e; for (auto& d : desktops()) if (p.parent_path() == d && std::filesystem::exists(p, e)) return true; return false; }
std::vector<LaunchApp> installed_apps() {
  (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); std::vector<LaunchApp> v; com_ptr<IShellItem> dir; com_ptr<IEnumShellItems> e;
  if (SUCCEEDED(SHGetKnownFolderItem(FOLDERID_AppsFolder, KF_FLAG_DEFAULT, nullptr, IID_PPV_ARGS(dir.put()))) && SUCCEEDED(dir->BindToHandler(nullptr, BHID_EnumItems, IID_PPV_ARGS(e.put())))) for (com_ptr<IShellItem> i; v.size() < 2000 && e->Next(1, i.put(), nullptr) == S_OK; i = nullptr) {
    auto text = [&](SIGDN k) { LPWSTR s = nullptr; std::wstring r; if (SUCCEEDED(i->GetDisplayName(k, &s)) && s) r = s; CoTaskMemFree(s); return r; }; LaunchApp a; a.name = text(SIGDN_NORMALDISPLAY); auto id = text(SIGDN_PARENTRELATIVEPARSING); if (!worth_showing(a.name, id) || id == L"Microsoft.Windows.Explorer") continue; a.target = L"shell:AppsFolder\\" + id; a.cat = category_of(a.name, id); v.push_back(std::move(a)); }
  add_missing(v, desktop_apps()); v.push_back({ro::kFilesApp, kOurFiles, LaunchCat::Tools}); v.push_back({ro::kOurSettings, kOurSettings, LaunchCat::Tools}); sort_apps(v); return v;
}
bool open_as_admin(const std::wstring& t) { SHELLEXECUTEINFOW s{sizeof s}; s.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC; s.lpVerb = L"runas"; s.lpFile = t.c_str(); s.nShow = SW_SHOWNORMAL; return ShellExecuteExW(&s) != FALSE; }
bool do_power(Power p) {
  if (p == Power::Lock) return LockWorkStation() != FALSE; if (p == Power::Sleep) { if (IsPwrSuspendAllowed()) return SetSuspendState(FALSE, FALSE, FALSE) != FALSE; return PostMessageW(HWND_BROADCAST, WM_SYSCOMMAND, SC_MONITORPOWER, 2) != FALSE; }  // laptopurile noi adorm când se stinge ecranul
  if (p != Power::SignOut) { HANDLE t; TOKEN_PRIVILEGES k{1, {{{}, SE_PRIVILEGE_ENABLED}}}; if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &t)) return false; LookupPrivilegeValueW(nullptr, SE_SHUTDOWN_NAME, &k.Privileges[0].Luid); AdjustTokenPrivileges(t, FALSE, &k, 0, nullptr, nullptr); CloseHandle(t); }
  return ExitWindowsEx(p == Power::SignOut ? EWX_LOGOFF : p == Power::Restart ? EWX_REBOOT | EWX_RESTARTAPPS : EWX_POWEROFF | EWX_HYBRID_SHUTDOWN, SHTDN_REASON_MAJOR_OTHER | SHTDN_REASON_FLAG_PLANNED) != FALSE;
}
