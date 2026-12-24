// SPDX-License-Identifier: GPL-3.0-only
#include "app/system_info.h"
#include "core/safely.h"
#include <winsock2.h>
#include <iphlpapi.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>
#include <netlistmgr.h>
#include <pdh.h>
#include <powrprof.h>
#include <pdhmsg.h>
#include <wbemidl.h>
#include <winrt/base.h>
#include <algorithm>
#include <atomic>
#include <map>
#include <memory>
#include <thread>
#pragma comment(lib, "powrprof.lib")
#pragma comment(lib, "iphlpapi")
#pragma comment(lib, "wbemuuid")
#pragma comment(lib, "oleaut32")
#pragma comment(lib, "pdh")
using winrt::com_ptr;
struct GameMeter {  // placa video și viteza procesorului, din contoarele Windows, pe un fir al lor (prima citire ține un sfert de secundă); numai cât se vede panoul de joc. Temperaturi și ventilatoare nu există fără drepturi de administrator, deci nu le arătăm
  struct Work {
    std::atomic<int> gpu = -1, mhz = 0; HANDLE halt = CreateEventW(nullptr, TRUE, FALSE, nullptr); ~Work() { CloseHandle(halt); }
    static int load(PDH_HCOUNTER c, std::vector<uint8_t>& mem) {
      DWORD z = DWORD(mem.size()), n = 0; auto ask = [&] { return PdhGetFormattedCounterArrayW(c, PDH_FMT_DOUBLE, &z, &n, reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(mem.data())); }; auto r = ask(); if (r == PDH_STATUS(PDH_MORE_DATA)) { mem.resize(z + 4096); z = DWORD(mem.size()); r = ask(); } if (r != ERROR_SUCCESS) return -1;
      std::map<std::wstring_view, double> sum; auto* i = reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(mem.data()); for (DWORD k = 0; k < n; ++k) if (i[k].FmtValue.CStatus == ERROR_SUCCESS) { std::wstring_view w = i[k].szName; auto p = w.find(L"luid_"); sum[p == w.npos ? w : w.substr(p)] += i[k].FmtValue.doubleValue; } double top = 0; for (auto& [k, x] : sum) top = std::max(top, x); return std::clamp(int(top + .5), 0, 100); }  // cel mai încărcat motor, ca în Managerul de activități
    void run() {
      SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); PDH_HQUERY q = nullptr; PDH_HCOUNTER g = nullptr, f = nullptr; if (PdhOpenQueryW(nullptr, 0, &q) != ERROR_SUCCESS) return; PdhAddEnglishCounterW(q, L"\\GPU Engine(*)\\Utilization Percentage", 0, &g); PdhAddEnglishCounterW(q, L"\\Processor Information(_Total)\\Actual Frequency", 0, &f); PdhCollectQueryData(q); std::vector<uint8_t> mem;
      for (DWORD wait = 1000; WaitForSingleObject(halt, wait) == WAIT_TIMEOUT; wait = 3000) { if (PdhCollectQueryData(q) != ERROR_SUCCESS) continue; PDH_FMT_COUNTERVALUE v{}; if (f && PdhGetFormattedCounterValue(f, PDH_FMT_DOUBLE, nullptr, &v) == ERROR_SUCCESS) mhz = v.doubleValue > 100 && v.doubleValue < 9000 ? int(v.doubleValue) : 0; if (g) gpu = load(g, mem); } PdhCloseQuery(q); }
  };
  std::shared_ptr<Work> w; ~GameMeter() { close(); } void close() { if (w) SetEvent(w->halt); w.reset(); }
  void read(SysInfo& s) { if (!w) { w = std::make_shared<Work>(); std::thread([k = w] { safely([&] { k->run(); }); }).detach(); ULONGLONG kb = 0; if (GetPhysicallyInstalledSystemMemory(&kb)) s.mem_all = float(double(kb) / 1048576); } s.gpu = w->gpu; s.mhz = w->mhz; }
};
struct SystemInfo::Com { GameMeter game; com_ptr<IAudioEndpointVolume> v; uint64_t at = 0; IAudioEndpointVolume* volume() { auto n = GetTickCount64(); if (!v || n - at > 20'000) { at = n; v = nullptr; com_ptr<IMMDeviceEnumerator> e; com_ptr<IMMDevice> d; if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(e.put()))) && SUCCEEDED(e->GetDefaultAudioEndpoint(eRender, eMultimedia, d.put()))) d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, v.put_void()); } return v.get(); } };
SystemInfo::SystemInfo() : c_(std::make_unique<Com>()) {} SystemInfo::~SystemInfo() = default;
static void read_net(SysInfo& s) {
  s.online = s.wifi = false; s.net.clear(); (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); com_ptr<INetworkListManager> m; com_ptr<IEnumNetworks> e; if (FAILED(CoCreateInstance(CLSID_NetworkListManager, nullptr, CLSCTX_ALL, IID_PPV_ARGS(m.put())))) return; VARIANT_BOOL on = VARIANT_FALSE; m->get_IsConnectedToInternet(&on); s.online = on == VARIANT_TRUE;
  if (SUCCEEDED(m->GetNetworks(NLM_ENUM_NETWORK_CONNECTED, e.put()))) { com_ptr<INetwork> n; ULONG got = 0; while (e->Next(1, n.put(), &got) == S_OK && got) { BSTR b = nullptr; VARIANT_BOOL net = VARIANT_FALSE; n->get_IsConnectedToInternet(&net); if ((s.net.empty() || net == VARIANT_TRUE) && SUCCEEDED(n->GetName(&b)) && b) s.net = b; if (b) SysFreeString(b); n = nullptr; if (net == VARIANT_TRUE) break; } }
  ULONG z = 16'384; std::vector<uint8_t> b(z); auto* a = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(b.data()); ULONG f = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER | GAA_FLAG_SKIP_UNICAST; ULONG r = GetAdaptersAddresses(AF_UNSPEC, f, nullptr, a, &z); if (r == ERROR_BUFFER_OVERFLOW) { b.resize(z); a = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(b.data()); r = GetAdaptersAddresses(AF_UNSPEC, f, nullptr, a, &z); }
  if (r == ERROR_SUCCESS) for (; a; a = a->Next) if (a->IfType == IF_TYPE_IEEE80211 && a->OperStatus == IfOperStatusUp) s.wifi = true;
}
static std::optional<bool> g_battery; void pretend_battery(std::optional<bool> b) { g_battery = b; }
int battery_shown(const PowerFacts& p) { return p.flag & 128 || !p.present || p.ups || p.percent > 100 ? -1 : p.percent; }
static int battery_now(bool* plugged = nullptr) {
  SYSTEM_POWER_STATUS p{}; if (!GetSystemPowerStatus(&p) || p.BatteryFlag & 128) return -1; SYSTEM_POWER_CAPABILITIES c{}; bool ok = GetPwrCapabilities(&c); if (plugged) *plugged = p.ACLineStatus == 1;
  return battery_shown({p.BatteryFlag, p.BatteryLifePercent, !ok || c.SystemBatteriesPresent, ok && c.BatteriesAreShortTerm}); }
bool has_battery() { return g_battery ? *g_battery : battery_now() >= 0; }
void SystemInfo::read(SysInfo& s, const SysNeeds& n) {
  int64_t t = int64_t(GetTickCount64()); if (n.battery) { bool plugged = false; s.battery = g_battery && !*g_battery ? -1 : battery_now(&plugged); s.charging = s.battery >= 0 && plugged; }
  if (n.cpu) { FILETIME i, k, u; auto v = [](FILETIME f) { return uint64_t(f.dwHighDateTime) << 32 | f.dwLowDateTime; }; if (GetSystemTimes(&i, &k, &u)) if (int c = cpu_.step(v(i), v(k) + v(u)); c >= 0) s.cpu = c; MEMORYSTATUSEX m{sizeof m}; if (GlobalMemoryStatusEx(&m)) { s.mem = int(m.dwMemoryLoad); s.mem_gb = float(double(m.ullTotalPhys - m.ullAvailPhys) / 1073741824.); if (s.mem_all <= 0) s.mem_all = float(double(m.ullTotalPhys) / 1073741824.); } }
  if (n.disk && (s.disk_gb < 0 || t - disk_at_ > 60'000)) { disk_at_ = t; wchar_t w[MAX_PATH]; ULARGE_INTEGER f{}, all{}; if (GetWindowsDirectoryW(w, MAX_PATH)) { w[3] = 0; if (GetDiskFreeSpaceExW(w, &f, &all, nullptr)) { s.disk_gb = int64_t(f.QuadPart >> 30); s.disk_all = int64_t(all.QuadPart >> 30); } } }
  if (n.volume) { float v = 0; BOOL q = FALSE; auto* e = c_->volume(); if (e && SUCCEEDED(e->GetMasterVolumeLevelScalar(&v))) { e->GetMute(&q); s.volume = int(v * 100 + .5f); s.muted = q; } else { c_->v = nullptr; s.volume = -1; } }
  if (n.game) c_->game.read(s); else c_->game.close();
  if (n.net && (!net_at_ || t - net_at_ > 30'000)) { net_at_ = t; read_net(s); }
}
bool SystemInfo::set_volume(int p) { auto* e = c_->volume(); return e && SUCCEEDED(e->SetMasterVolumeLevelScalar(std::clamp(p, 0, 100) / 100.f, nullptr)) && (p <= 0 || SUCCEEDED(e->SetMute(FALSE, nullptr))); }
bool SystemInfo::set_muted(bool m) { auto* e = c_->volume(); return e && SUCCEEDED(e->SetMute(m, nullptr)); }

static com_ptr<IWbemServices> wmi() { (void)CoInitializeEx(nullptr, COINIT_MULTITHREADED); com_ptr<IWbemLocator> l; com_ptr<IWbemServices> s; BSTR ns = SysAllocString(L"root\\wmi"); if (SUCCEEDED(CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(l.put()))) && SUCCEEDED(l->ConnectServer(ns, nullptr, nullptr, nullptr, WBEM_FLAG_CONNECT_USE_MAX_WAIT, nullptr, nullptr, s.put()))) CoSetProxyBlanket(s.get(), RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr, RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE, nullptr, EOAC_NONE); SysFreeString(ns); return s; }
static com_ptr<IWbemClassObject> first(IWbemServices* s, const wchar_t* q) { com_ptr<IEnumWbemClassObject> e; com_ptr<IWbemClassObject> o; BSTR a = SysAllocString(L"WQL"), b = SysAllocString(q); ULONG n = 0; if (s && SUCCEEDED(s->ExecQuery(a, b, WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY, nullptr, e.put()))) e->Next(3000, 1, o.put(), &n); SysFreeString(a); SysFreeString(b); return o; }
std::optional<int> read_brightness() { auto s = wmi(); auto o = first(s.get(), L"SELECT CurrentBrightness FROM WmiMonitorBrightness WHERE Active=TRUE"); if (!o) return {}; VARIANT v; VariantInit(&v); std::optional<int> r; if (SUCCEEDED(o->Get(L"CurrentBrightness", 0, &v, nullptr, nullptr))) { if (v.vt == VT_UI1) r = v.bVal; else if (v.vt == VT_I4) r = v.lVal; } VariantClear(&v); return r; }
bool set_brightness(int pct) {
  auto s = wmi(); auto o = first(s.get(), L"SELECT * FROM WmiMonitorBrightnessMethods WHERE Active=TRUE"); if (!o) return false; VARIANT path; VariantInit(&path); if (FAILED(o->Get(L"__PATH", 0, &path, nullptr, nullptr)) || path.vt != VT_BSTR) return false; bool ok = false; com_ptr<IWbemClassObject> c, in, p; BSTR cls = SysAllocString(L"WmiMonitorBrightnessMethods"), m = SysAllocString(L"WmiSetBrightness");
  if (SUCCEEDED(s->GetObject(cls, 0, nullptr, c.put(), nullptr)) && SUCCEEDED(c->GetMethod(m, 0, in.put(), nullptr)) && SUCCEEDED(in->SpawnInstance(0, p.put()))) { VARIANT t, b; t.vt = VT_I4; t.lVal = 0; b.vt = VT_UI1; b.bVal = BYTE(std::clamp(pct, 5, 100)); p->Put(L"Timeout", 0, &t, 0); p->Put(L"Brightness", 0, &b, 0); ok = SUCCEEDED(s->ExecMethod(path.bstrVal, m, 0, nullptr, p.get(), nullptr, nullptr)); } SysFreeString(cls); SysFreeString(m); VariantClear(&path); return ok;
}
