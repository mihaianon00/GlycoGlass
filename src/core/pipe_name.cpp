// SPDX-License-Identifier: GPL-3.0-only
#include "core/pipe_name.h"
#include "core/app_name.h"
#include <windows.h>
#include <sddl.h>
#include <vector>
std::wstring current_sid() {
  HANDLE t; if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t)) return {};
  DWORD n = 0; GetTokenInformation(t, TokenUser, nullptr, 0, &n); std::vector<BYTE> b(n); std::wstring r; LPWSTR s = nullptr;
  if (GetTokenInformation(t, TokenUser, b.data(), n, &n) && ConvertSidToStringSidW(reinterpret_cast<TOKEN_USER*>(b.data())->User.Sid, &s)) { r = s; LocalFree(s); }
  CloseHandle(t); return r;
}
std::wstring pipe_name() { return std::wstring(L"\\\\.\\pipe\\") + kStoreName + L"-v1-" + current_sid(); }
