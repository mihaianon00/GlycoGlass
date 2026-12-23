// SPDX-License-Identifier: GPL-3.0-only
#include "app/install.h"
#include "core/app_name.h"
#include "core/strings_ro.h"
#include "setup/setup_view.h"
#include <windows.h>
#include <shellapi.h>
#include <shlobj_core.h>
// Instalatorul: un singur fișier, cu cele două programe înăuntru. Nu descarcă nimic și nu cere drepturi de administrator.
static std::string_view piece(const wchar_t* n) { HRSRC r = FindResourceW(nullptr, n, RT_RCDATA); HGLOBAL h = r ? LoadResource(nullptr, r) : nullptr; auto* p = h ? static_cast<const char*>(LockResource(h)) : nullptr; return p ? std::string_view(p, SizeofResource(nullptr, r)) : std::string_view(); }
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
  HANDLE one = CreateMutexW(nullptr, FALSE, L"Local\\GlycoGlass-instalare"); if (GetLastError() == ERROR_ALREADY_EXISTS) return 0; SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  auto plan = install_plan(); if (auto a = installed_app(plan.reg); !a.empty()) plan.dir = a.parent_path(); std::error_code e; SetupView v; v.update = std::filesystem::exists(plan.dir / L"app.exe", e); v.autostart = starts_with_windows(); v.where = plan.dir.wstring(); if (v.update) v.desktop = std::filesystem::exists(plan.desktop / (std::wstring(kAppName) + L".lnk"), e) || installed_app(plan.reg).empty();
  v.start = [&] { ShellExecuteW(nullptr, L"open", (plan.dir / L"app.exe").c_str(), nullptr, plan.dir.c_str(), SW_SHOWNORMAL); PostQuitMessage(0); };
  bool other = false; v.language = [&](bool) { other = true; PostQuitMessage(0); };
  int r = setup_window(v, ro::kSetupTitle, [&] { if (!ask_to_close(12'000)) return SetupView::CloseIt; auto p = plan; p.autostart = v.autostart; if (!v.desktop) p.desktop.clear(); if (!install(p, {piece(L"PIECE_APP"), piece(L"PIECE_GUARD")}, v.why)) return SetupView::Failed; start_with_windows(p.autostart, (p.dir / L"app.exe").wstring()); { PWSTR d = nullptr; if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &d))) save_language(std::filesystem::path(d) / kStoreName, speak_english()); CoTaskMemFree(d); } return SetupView::Done; });
  CloseHandle(one); if (other) { wchar_t me[MAX_PATH]; GetModuleFileNameW(nullptr, me, MAX_PATH); ShellExecuteW(nullptr, L"open", me, speak_english() ? L"--limba ro" : L"--limba en", nullptr, SW_SHOWNORMAL); } return r;
}
