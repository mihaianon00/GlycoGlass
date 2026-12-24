// SPDX-License-Identifier: GPL-3.0-only
#include "app/bt_pair.h"
#include <windows.h>
#include <bluetoothapis.h>
#include <format>
#pragma comment(lib, "Bthprops.lib")
static constexpr GUID kNap{0x00001116, 0x0000, 0x1000, {0x80, 0x00, 0x00, 0x80, 0x5F, 0x9B, 0x34, 0xFB}};  // Network Access Point: rețeaua pe care o împarte telefonul
static bool has_radio() { BLUETOOTH_FIND_RADIO_PARAMS p{sizeof p}; HANDLE r = nullptr; auto f = BluetoothFindFirstRadio(&p, &r); if (!f) return false; CloseHandle(r); BluetoothFindRadioClose(f); return true; }
template <class F> static void every(bool ask, F f) {
  BLUETOOTH_DEVICE_SEARCH_PARAMS s{sizeof s}; s.fReturnAuthenticated = s.fReturnRemembered = s.fReturnConnected = TRUE; s.fReturnUnknown = s.fIssueInquiry = ask; s.cTimeoutMultiplier = 5; BLUETOOTH_DEVICE_INFO d{sizeof d}; auto h = BluetoothFindFirstDevice(&s, &d); if (!h) return;
  do { if (!f(d)) break; d = {sizeof d}; } while (BluetoothFindNextDevice(h, &d)); BluetoothFindDeviceClose(h);
}
std::vector<BtPhone> bt_look(bool ask, bool* radio) {
  std::vector<BtPhone> v; bool on = has_radio(); if (radio) *radio = on; if (!on) return v;
  every(ask, [&](const BLUETOOTH_DEVICE_INFO& d) { if (GET_COD_MAJOR(d.ulClassofDevice) == COD_MAJOR_PHONE && d.szName[0]) v.push_back({d.Address.ullLong, d.szName, d.fAuthenticated != FALSE}); return v.size() < 12; }); return v;
}
static bool device(uint64_t addr, BLUETOOTH_DEVICE_INFO& out) { bool ok = false; for (bool ask : {false, true}) { every(ask, [&](const BLUETOOTH_DEVICE_INFO& d) { if (d.Address.ullLong != addr) return true; out = d; ok = true; return false; }); if (ok) return true; } return false; }
struct Asking { const std::function<bool(const std::wstring&)>* same; bool refused = false; };
static BOOL CALLBACK on_code(LPVOID ctx, PBLUETOOTH_AUTHENTICATION_CALLBACK_PARAMS p) {
  auto* a = static_cast<Asking*>(ctx); BLUETOOTH_AUTHENTICATE_RESPONSE r{}; r.bthAddressRemote = p->deviceInfo.Address; r.authMethod = p->authenticationMethod; bool yes = false;
  if (p->authenticationMethod == BLUETOOTH_AUTHENTICATION_METHOD_NUMERIC_COMPARISON) { yes = (*a->same)(std::format(L"{:06}", p->Numeric_Value)); r.numericCompInfo.NumericValue = p->Numeric_Value; }  // celelalte feluri nu arată un cod pe amândouă ecranele, deci nu le primim
  r.negativeResponse = !yes; a->refused = !yes; BluetoothSendAuthenticationResponseEx(nullptr, &r); return TRUE;
}
BtResult bt_pair(uint64_t addr, const std::function<bool(const std::wstring&)>& same) {
  if (!has_radio()) return BtResult::NoRadio; BLUETOOTH_DEVICE_INFO d{sizeof d}; if (!device(addr, d)) return BtResult::Failed; if (d.fAuthenticated) return BtResult::Paired;
  Asking a{&same}; HBLUETOOTH_AUTHENTICATION_REGISTRATION reg = nullptr; if (BluetoothRegisterForAuthenticationEx(&d, &reg, on_code, &a) != ERROR_SUCCESS) return BtResult::Failed;
  DWORD e = BluetoothAuthenticateDeviceEx(nullptr, nullptr, &d, nullptr, MITMProtectionRequiredGeneralBonding); BluetoothUnregisterAuthentication(reg); return e == ERROR_SUCCESS || e == ERROR_NO_MORE_ITEMS ? BtResult::Paired : a.refused ? BtResult::Refused : BtResult::Failed;
}
bool bt_network(uint64_t addr) {
  BLUETOOTH_DEVICE_INFO d{sizeof d}; if (!device(addr, d) || !d.fAuthenticated) return false; auto there = [&] { GUID g[64]; DWORD n = 64; if (BluetoothEnumerateInstalledServices(nullptr, &d, &n, g) != ERROR_SUCCESS) return false; for (DWORD i = 0; i < n && i < 64; ++i) if (g[i] == kNap) return true; return false; };
  return there() || BluetoothSetServiceState(nullptr, &d, &kNap, BLUETOOTH_SERVICE_ENABLE) == ERROR_SUCCESS || there();
}
