// SPDX-License-Identifier: GPL-3.0-only
#include "app/state_helper.h"
#include <windows.h>
#include <objbase.h>
int state_helper(int n, wchar_t** a) {
  if (n < 3) return 1; std::wstring what = a[2]; std::string out; if (what == L"notificari") out = pack_notices(read_notices()); else if (what == L"sterge") { std::vector<uint32_t> v; for (int i = 3; i < n; ++i) v.push_back(uint32_t(wcstoul(a[i], nullptr, 10))); drop_notices(v); out = "da\n"; }
  else if (what == L"birou") { (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); out = pack_read(read_desk()); } else if (what == L"aseaza" && n == 4) { (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); Sleep(400); put_back_desk(a[3]); return 0; }
  else if (what == L"radio") { auto r = read_radios(); out = std::to_string(r.wifi) + " " + std::to_string(r.bluetooth); } else if (what == L"comuta" && n == 5) out = set_radio(a[3][0] == L'w' ? RadioKey::Wifi : RadioKey::Bluetooth, a[4][0] == L'1') ? "1" : "0"; else return 1;
  HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE); size_t at = 0; DWORD w = 0; while (at < out.size() && WriteFile(h, out.data() + at, DWORD(out.size() - at), &w, nullptr) && w) at += w; return 0;
}
static std::string ask(const std::wstring& args) {
  SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE}; HANDLE r = nullptr, w = nullptr; if (!CreatePipe(&r, &w, &sa, 0)) return {}; SetHandleInformation(r, HANDLE_FLAG_INHERIT, 0); wchar_t e[MAX_PATH]; GetModuleFileNameW(nullptr, e, MAX_PATH); std::wstring c = L"\"" + std::wstring(e) + L"\" --stare " + args;
  STARTUPINFOEXW si{}; si.StartupInfo.cb = sizeof si; si.StartupInfo.dwFlags = STARTF_USESTDHANDLES; si.StartupInfo.hStdOutput = w; SIZE_T z = 0; InitializeProcThreadAttributeList(nullptr, 1, 0, &z); std::string mem(z, 0); si.lpAttributeList = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(mem.data()); PROCESS_INFORMATION pi{}; bool ok = InitializeProcThreadAttributeList(si.lpAttributeList, 1, 0, &z) && UpdateProcThreadAttribute(si.lpAttributeList, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, &w, sizeof w, nullptr, nullptr) && CreateProcessW(e, c.data(), nullptr, nullptr, TRUE, EXTENDED_STARTUPINFO_PRESENT, nullptr, nullptr, &si.StartupInfo, &pi);  // moștenește numai capătul conductei
  if (z) DeleteProcThreadAttributeList(si.lpAttributeList); CloseHandle(w); std::string out; if (ok) { char b[4096]; ULONGLONG end = GetTickCount64() + 12'000; for (;;) { DWORD n = 0; if (!PeekNamedPipe(r, nullptr, 0, nullptr, &n, nullptr)) break; if (!n) { if (GetTickCount64() > end) { TerminateProcess(pi.hProcess, 1); break; } Sleep(8); continue; } if (!ReadFile(r, b, sizeof b, &n, nullptr) || !n || out.size() > 400'000) break; out.append(b, n); } CloseHandle(pi.hThread); CloseHandle(pi.hProcess); } CloseHandle(r); return out;
}
std::optional<Notices> ask_notices() { return unpack_notices(ask(L"notificari")); }
void ask_drop(const std::vector<uint32_t>& v) { std::wstring s = L"sterge"; for (auto i : v) s += L" " + std::to_wstring(i); ask(s); }
RadioStates ask_radios() { RadioStates r; if (auto t = ask(L"radio"); sscanf_s(t.c_str(), "%d %d", &r.wifi, &r.bluetooth) != 2) return {}; return r; }
bool ask_radio(RadioKey k, bool on) { return ask(std::wstring(L"comuta ") + (k == RadioKey::Wifi ? L"w" : L"b") + (on ? L" 1" : L" 0")) == "1"; }
std::optional<DeskRead> ask_desk() { return unpack_read(ask(L"birou")); }
