// SPDX-License-Identifier: GPL-3.0-only
#include "guard/secrets.h"
#include "core/app_name.h"
#include <windows.h>
#include <wincred.h>
static std::wstring target(const wchar_t* s) { return std::wstring(kStoreName) + L"/" + s; }
bool save_secret(std::string_view v, const wchar_t* slot) {
  auto t = target(slot); std::string copy(v); CREDENTIALW c{}; c.Type = CRED_TYPE_GENERIC; c.TargetName = t.data(); c.CredentialBlob = reinterpret_cast<LPBYTE>(copy.data()); c.CredentialBlobSize = DWORD(copy.size()); c.Persist = CRED_PERSIST_LOCAL_MACHINE; c.UserName = const_cast<LPWSTR>(kAppName);
  bool ok = CredWriteW(&c, 0); SecureZeroMemory(copy.data(), copy.size()); return ok;
}
std::optional<std::string> load_secret(const wchar_t* slot) {
  PCREDENTIALW c; if (!CredReadW(target(slot).c_str(), CRED_TYPE_GENERIC, 0, &c)) return {};
  std::string s(reinterpret_cast<char*>(c->CredentialBlob), c->CredentialBlobSize); SecureZeroMemory(c->CredentialBlob, c->CredentialBlobSize); CredFree(c); return s;
}
void delete_secret(const wchar_t* slot) { CredDeleteW(target(slot).c_str(), CRED_TYPE_GENERIC, 0); }
