// SPDX-License-Identifier: GPL-3.0-only
#include "app/install.h"
#include "app/theme_view.h"
#include "app/wallpaper.h"
#include "core/app_name.h"
#include "core/my_data.h"
#include "core/news.h"
#include "core/settings.h"
#include "core/strings_ro.h"
#include "guard/help_send.h"
#include "guard/secrets.h"
#include "setup/setup_view.h"
#include <windows.h>
#include <shlobj_core.h>
#include <shobjidl_core.h>
#include <fstream>
#include <winrt/base.h>
namespace fs = std::filesystem;
const wchar_t kRunKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"; const wchar_t kUninstallKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\GlycoGlass";
static fs::path known(REFKNOWNFOLDERID id) { PWSTR p = nullptr; fs::path r; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p))) r = p; CoTaskMemFree(p); return r; }
InstallPlan install_plan() { InstallPlan p; p.dir = known(FOLDERID_LocalAppData) / L"Programs" / kAppName; p.desktop = known(FOLDERID_Desktop); p.menu = known(FOLDERID_Programs); p.reg = kUninstallKey; return p; }
fs::path installed_app(const std::wstring& reg) { wchar_t b[MAX_PATH * 2]; DWORD n = sizeof b; if (RegGetValueW(HKEY_CURRENT_USER, reg.c_str(), L"InstallLocation", RRF_RT_REG_SZ, nullptr, b, &n) != ERROR_SUCCESS) return {}; std::error_code e; auto p = fs::path(b) / L"app.exe"; return fs::exists(p, e) ? p : fs::path(); }
UINT close_message() { static const UINT m = RegisterWindowMessageW(L"GlycoGlass-inchide"); return m; }
bool still_running() { RunOptions o; return running(Part::App, o) || running(Part::Guard, o); }
bool close_files(DWORD only) {  // fereastra Fișiere are procesul ei: rămasă deschisă, ar merge mai departe cu programul vechi. Cât copiază ceva e blocată și o așteptăm
  struct Look { DWORD only; bool any; } k{only, false}; EnumWindows([](HWND h, LPARAM l) -> BOOL { auto& k = *reinterpret_cast<Look*>(l); wchar_t c[40] = L""; DWORD pid = 0; GetClassNameW(h, c, 40); GetWindowThreadProcessId(h, &pid); if (wcscmp(c, kAppName) || !(GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_APPWINDOW) || (k.only && pid != k.only)) return TRUE; k.any = true; if (IsWindowEnabled(h)) PostMessageW(h, WM_CLOSE, 0, 0); return TRUE; }, LPARAM(&k)); return k.any; }
bool ask_to_close(int wait) { if (HWND h = FindWindowW(kAppWindow, L"")) PostMessageW(h, close_message(), 0, 0); auto end = GetTickCount64() + wait; while (int(close_files()) + int(still_running())) { if (GetTickCount64() > end) return false; Sleep(100); } return true; }
static bool starts(const wchar_t* name) { wchar_t b[600]; DWORD n = sizeof b; return RegGetValueW(HKEY_CURRENT_USER, kRunKey, name, RRF_RT_REG_SZ, nullptr, b, &n) == ERROR_SUCCESS; }
bool starts_with_windows() { return starts(kAppName) || starts(kStoreName); }
void start_with_windows(bool on, const std::wstring& exe) { RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, kStoreName); if (!on) { RegDeleteKeyValueW(HKEY_CURRENT_USER, kRunKey, kAppName); return; } auto v = L"\"" + exe + L"\""; RegSetKeyValueW(HKEY_CURRENT_USER, kRunKey, kAppName, REG_SZ, v.c_str(), DWORD((v.size() + 1) * 2)); }
bool make_shortcut(const fs::path& lnk, const fs::path& to) { try { auto l = winrt::create_instance<IShellLinkW>(CLSID_ShellLink); l->SetPath(to.c_str()); l->SetWorkingDirectory(to.parent_path().c_str()); l->SetDescription(kAppName); l->SetIconLocation(to.c_str(), 0); std::error_code e; fs::create_directories(lnk.parent_path(), e); return SUCCEEDED(l.as<IPersistFile>()->Save(lnk.c_str(), TRUE)); } catch (const winrt::hresult_error&) { return false; } }
static void move_away(const fs::path& f) { static int k = 0; std::error_code e; auto away = fs::temp_directory_path(e) / (L"glycoglass-vechi-" + std::to_wstring(GetTickCount64()) + L"-" + std::to_wstring(++k) + L".exe"); MoveFileExW(f.c_str(), away.c_str(), MOVEFILE_REPLACE_EXISTING); }  // numai la dezinstalare: un program care rulează nu se poate șterge, dar se poate muta
static bool leftover(const fs::path& f) { auto n = f.filename().wstring(); return n.ends_with(L".vechi") && (n.starts_with(L"app.exe.") || n.starts_with(L"guard.exe.")); }  // programele vechi puse deoparte la o actualizare
static void clear_old(const fs::path& d, bool leave) { std::error_code e; std::vector<fs::path> v; for (auto& x : fs::directory_iterator(d, e)) if (leftover(x.path())) v.push_back(x.path()); for (auto& f : v) if (!fs::remove(f, e) && leave) move_away(f); }
static void set_aside(const fs::path& f) { auto old = fs::path(f) += L"." + std::to_wstring(GetTickCount64()) + L".vechi"; MoveFileExW(f.c_str(), old.c_str(), 0); }
static bool put(const fs::path& to, std::string_view bytes) {  // întâi alături, apoi verificat, apoi la locul lui: o întrerupere nu lasă un program pe jumătate
  auto tmp = fs::path(to) += L".nou"; { std::ofstream f(tmp, std::ios::binary | std::ios::trunc); f.write(bytes.data(), std::streamsize(bytes.size())); if (!f.flush()) return false; } std::ifstream i(tmp, std::ios::binary); std::string back((std::istreambuf_iterator<char>(i)), {}); i.close(); if (back != bytes) return false;
  for (int k = 0; k < 20; ++k) { if (MoveFileExW(tmp.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return true; if (k == 2) set_aside(to); Sleep(150); }  // o fereastră a noastră rămasă deschisă ține fișierul ocupat: îl dăm la o parte
  DeleteFileW(tmp.c_str()); return false; }
bool install(const InstallPlan& p, const Payload& w, std::wstring& why) {
  std::error_code e; if (w.app.size() < 2 || w.guard.size() < 2 || !w.app.starts_with("MZ") || !w.guard.starts_with("MZ")) { why = ro::kSetupBroken; return false; } fs::create_directories(p.dir, e); if (!e) clear_old(p.dir, false); if (e || !put(p.dir / L"guard.exe", w.guard) || !put(p.dir / L"app.exe", w.app)) { why = ro::kSetupNoWrite; return false; }
  auto app = p.dir / L"app.exe", name = fs::path(std::wstring(kAppName) + L".lnk"); if (!p.menu.empty()) make_shortcut(p.menu / name, app); if (!p.desktop.empty()) make_shortcut(p.desktop / name, app);
  if (!p.reg.empty()) { auto set = [&](const wchar_t* n, const std::wstring& v) { RegSetKeyValueW(HKEY_CURRENT_USER, p.reg.c_str(), n, REG_SZ, v.c_str(), DWORD((v.size() + 1) * 2)); }; auto num = [&](const wchar_t* n, DWORD v) { RegSetKeyValueW(HKEY_CURRENT_USER, p.reg.c_str(), n, REG_DWORD, &v, sizeof v); }; set(L"DisplayName", kAppName); set(L"DisplayVersion", std::wstring(kVersion, kVersion + sizeof kVersion - 1)); set(L"Publisher", ro::kPublisher); set(L"DisplayIcon", app.wstring()); set(L"InstallLocation", p.dir.wstring()); set(L"UninstallString", L"\"" + app.wstring() + L"\" --dezinstaleaza"); num(L"NoModify", 1); num(L"NoRepair", 1); num(L"EstimatedSize", DWORD((w.app.size() + w.guard.size()) / 1024)); if (p.autostart) start_with_windows(true, app.wstring()); }
  return true; }
bool uninstall(const InstallPlan& p) {
  std::error_code e; auto name = fs::path(std::wstring(kAppName) + L".lnk"); for (auto& d : {p.desktop, p.menu}) if (!d.empty()) fs::remove(d / name, e); if (!p.reg.empty()) { start_with_windows(false, {}); RegDeleteTreeW(HKEY_CURRENT_USER, p.reg.c_str()); }
  fs::remove(p.dir / L"guard.exe", e); auto app = p.dir / L"app.exe"; if (!fs::remove(app, e)) move_away(app); clear_old(p.dir, true);
  bool gone = !fs::exists(app, e) && !fs::exists(p.dir / L"guard.exe", e); if (fs::is_empty(p.dir, e)) fs::remove(p.dir, e); return gone; }
void wipe_everything(const RunOptions& o) {
  if (!o.demo.empty()) return; for (int i = 0; i < 80 && running(Part::Guard, o); ++i) Sleep(100); Sleep(1200); for (int i = 0; i < 100 && wall_saved(o.dir); ++i) Sleep(100);  // întâi se pune la loc fundalul omului
  bool used = wall_saved(o.dir); if (auto w = windows_walls()) for (auto& s : w->screens()) if (auto f = w->get(s); !f.empty() && f.starts_with(o.dir.wstring())) used = true; for (auto k : {L"nightscout", L"telefon", kTelegramSlot, kHookSlot, L"asistent", L"cod-adult"}) delete_secret(k); start_with_windows(false, {}); int left = 0; for (int i = 0; i < 5; ++i) { left = wipe_data(o.dir, used); if (!left) break; Sleep(400); } if (left) MessageBoxW(nullptr, ro::kWipeLeft, kAppName, MB_ICONWARNING | MB_SETFOREGROUND); }
int run_uninstaller(const RunOptions& o) {
  auto p = install_plan(); if (auto a = installed_app(p.reg); !a.empty()) p.dir = a.parent_path(); SetupView v; v.step = SetupView::RemoveAsk; v.where = p.dir.wstring();
  return setup_window(v, ro::kRemoveTitle, [&] { if (!ask_to_close(12'000)) return SetupView::CloseIt; if (v.data) wipe_everything(o); if (uninstall(p)) return SetupView::Removed; v.why = ro::kRemoveFail; return SetupView::Failed; }); }
