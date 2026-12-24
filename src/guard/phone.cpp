// SPDX-License-Identifier: GPL-3.0-only
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include "guard/phone.h"
#include "core/json.h"
#include "core/runtime.h"
#include "guard/http.h"
#include "guard/nightscout.h"
#include <algorithm>
#include <format>
static bool ip4(std::string_view h, unsigned (&a)[4]) { char t[24]{}; if (h.empty() || h.size() > 15 || h.find_first_not_of("0123456789.") != h.npos) return false; h.copy(t, sizeof t - 1); char x; return sscanf_s(t, "%u.%u.%u.%u%c", &a[0], &a[1], &a[2], &a[3], &x, 1u) == 4 && a[0] < 256 && a[1] < 256 && a[2] < 256 && a[3] < 256; }
bool near_host(std::string_view h) { unsigned a[4]; return ip4(h, a) && (a[0] == 10 || (a[0] == 172 && a[1] >= 16 && a[1] < 32) || (a[0] == 192 && a[1] == 168) || (a[0] == 169 && a[1] == 254)); }
std::string phone_address(std::string_view in) {
  std::string s(in); if (auto p = s.find("://"); p != s.npos) s.erase(0, p + 3); s.erase(0, std::min(s.find_first_not_of(" \t\r\n"), s.size())); s = s.substr(0, s.find_first_of("/ \t\r\n?#")); int port = kPhonePort;
  if (auto p = s.find(':'); p != s.npos) { auto t = s.substr(p + 1); if (t.empty() || t.size() > 5 || t.find_first_not_of("0123456789") != t.npos) return {}; port = std::stoi(t); s.resize(p); } if (port < 1 || port > 65535 || (!near_host(s) && !this_laptop(s))) return {}; return std::format("http://{}:{}", s, port);
}
struct Net { bool ok; Net() { WSADATA d; ok = WSAStartup(MAKEWORD(2, 2), &d) == 0; } ~Net() { if (ok) WSACleanup(); } };
struct Card { std::string me; int bits = 24; std::vector<std::string> gates; bool bluetooth = false, wifi = false, cable = false, real = false; };
static std::string text_of(const SOCKET_ADDRESS& a) { char t[64]{}; if (!a.lpSockaddr || a.lpSockaddr->sa_family != AF_INET || !inet_ntop(AF_INET, &reinterpret_cast<sockaddr_in*>(a.lpSockaddr)->sin_addr, t, sizeof t)) return {}; return t; }
static std::vector<Card> cards() {
  Net net; std::vector<Card> r; ULONG n = 32768; std::vector<BYTE> b; ULONG e; do { b.resize(n); e = GetAdaptersAddresses(AF_INET, GAA_FLAG_INCLUDE_GATEWAYS | GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER, nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES*>(b.data()), &n); } while (e == ERROR_BUFFER_OVERFLOW && b.size() < 1'000'000); if (e != ERROR_SUCCESS) return r;
  for (auto* a = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(b.data()); a; a = a->Next) {
    if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK || a->IfType == IF_TYPE_TUNNEL) continue; std::wstring d = a->Description ? a->Description : L""; Card c; c.bluetooth = d.find(L"Bluetooth") != d.npos; c.wifi = a->IfType == IF_TYPE_IEEE80211; c.cable = a->IfType == IF_TYPE_ETHERNET_CSMACD && (d.find(L"NDIS") != d.npos || d.find(L"NCM") != d.npos); c.real = c.bluetooth || c.cable || c.wifi || (a->IfType == IF_TYPE_ETHERNET_CSMACD && d.find(L"Virtual") == d.npos && d.find(L"VPN") == d.npos);
    for (auto* u = a->FirstUnicastAddress; u; u = u->Next) if (auto t = text_of(u->Address); near_host(t)) { c.me = t; c.bits = u->OnLinkPrefixLength; } for (auto* g = a->FirstGatewayAddress; g; g = g->Next) if (auto t = text_of(g->Address); near_host(t)) c.gates.push_back(t); if (auto t = text_of(a->Dhcpv4Server); near_host(t) && std::find(c.gates.begin(), c.gates.end(), t) == c.gates.end()) c.gates.push_back(t);  // fără internet, telefonul nu se dă drept poartă, dar el împarte adresele
    if (c.real && !c.me.empty()) r.push_back(std::move(c)); }
  return r;
}
std::vector<Near> near_doors() { std::vector<Near> r; auto all = cards(); for (auto w : {Road::Bluetooth, Road::Cable, Road::Wifi}) for (auto& c : all) if (w == Road::Bluetooth ? c.bluetooth : w == Road::Cable ? c.cable : c.wifi) for (auto& g : c.gates) r.push_back({g, w}); return r; }
std::vector<std::string> neighbours() {
  std::vector<std::string> r; for (auto& c : cards()) { unsigned a[4]; if (c.bits < 22 || !ip4(c.me, a)) continue; for (int i = 1; i < 255; ++i) if (auto h = std::format("{}.{}.{}.{}", a[0], a[1], a[2], i); h != c.me) r.push_back(h); } return r;
}
std::vector<std::string> open_doors(const std::vector<std::string>& hosts, int tmo, std::vector<std::string>* shut) {
  Net net; std::vector<std::string> r; if (!net.ok) return r; const size_t kAtOnce = 60;
  for (size_t from = 0; from < hosts.size(); from += kAtOnce) {
    std::vector<std::pair<SOCKET, std::string>> v; for (size_t i = from; i < std::min(hosts.size(), from + kAtOnce); ++i) { sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(u_short(kPhonePort)); if (!near_host(hosts[i]) || inet_pton(AF_INET, hosts[i].c_str(), &a.sin_addr) != 1) continue; SOCKET s = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP); if (s == INVALID_SOCKET) continue; u_long nb = 1; ioctlsocket(s, FIONBIO, &nb); connect(s, reinterpret_cast<sockaddr*>(&a), sizeof a); v.push_back({s, hosts[i]}); }
    std::vector<WSAPOLLFD> p; for (auto& x : v) p.push_back({x.first, POLLWRNORM, 0}); auto end = GetTickCount64() + tmo; size_t left = p.size();
    while (left && GetTickCount64() < end && WSAPoll(p.data(), ULONG(p.size()), INT(end - GetTickCount64())) > 0) for (size_t i = 0; i < p.size(); ++i) if (p[i].fd != INVALID_SOCKET && p[i].revents) { if (p[i].revents & POLLWRNORM && !(p[i].revents & (POLLERR | POLLHUP))) r.push_back(v[i].second); else if (shut) { int e = 0, n = sizeof e; if (getsockopt(v[i].first, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&e), &n) == 0 && e == WSAECONNREFUSED) shut->push_back(v[i].second); } p[i].fd = INVALID_SOCKET; --left; }
    for (auto& x : v) closesocket(x.first); }
  return r;
}
void parse_pebble(std::string_view t, FetchResult& r, uint64_t tick) {
  auto o = js::object(t); if (!o) return; auto first = [&](const wchar_t* k) -> std::optional<js::JsonObject> { auto a = js::arr(*o, k); if (!a || !a->Size() || a->GetAt(0).ValueType() != js::JsonValueType::Object) return {}; return a->GetObjectAt(0); };
  if (auto s = first(L"status")) if (auto n = js::num(*s, L"now"); n && *n > 1.6e12 && *n < 9e15 && !r.server_ms) { r.server_ms = int64_t(*n); r.server_tick = tick; }
  auto figure = [](const js::JsonObject& b, const wchar_t* k) -> std::optional<double> { auto n = js::num(b, k); if (!n) if (auto s = js::str(b, k)) { std::string q = *s; std::replace(q.begin(), q.end(), ',', '.'); char* e = nullptr; double v = std::strtod(q.c_str(), &e); if (e != q.c_str()) n = v; } if (!n || !(*n > 0 && *n < 1000)) return {}; return n; };  // aplicațiile scriu 0 și când nu știu: „0 U” ar fi o presupunere, deci nu îl arătăm
  if (auto b = first(L"bgs")) { r.extras.iob_u = figure(*b, L"iob"); r.extras.cob_g = figure(*b, L"cob"); }
}
FetchResult fetch_phone(const std::string& raw, std::string_view secret, int64_t since, int64_t now, int tmo) {
  FetchResult r; r.from = From::Phone; auto url = phone_address(raw); if (url.empty()) { r.status = FetchStatus::BadResponse; return r; } auto header = secret.empty() ? std::string() : "api-secret: " + sha1_hex(secret); int64_t want = std::clamp<int64_t>((now - since) / kMinute + 5, 5, 1000);
  auto a = http_get(std::format("{}/sgv.json?count={}&brief_mode=Y&all_data=Y", url, want), header, tmo); if (a.code == 0 || a.code == -1) return r; if (a.code == 401 || a.code == 403) { r.status = FetchStatus::Denied; return r; }
  const bool none = a.code == 200 && a.body.starts_with("Error"); if (a.code != 200 || (!none && !js::array(a.body))) { r.status = FetchStatus::BadResponse; return r; }  // GlucoDataHandler scrie „Error” cât timp nu are nicio valoare
  r.status = FetchStatus::Ok; r.server_ms = a.date_ms; r.server_tick = a.tick; if (!none) r.readings = parse_sgv(a.body); std::erase_if(r.readings, [&](auto& x) { return x.t_ms < since; }); if (auto p = http_get(url + "/pebble", header, tmo); p.code == 200) parse_pebble(p.body, r, p.tick); return r;
}
PhoneFound find_phone(std::string_view secret, bool everywhere) {
  std::vector<std::string> hosts; PhoneFound best; for (auto& d : near_doors()) { hosts.push_back(d.host); best.door |= d.way != Road::Wifi; } best.net = !cards().empty(); auto now = utc_now_ms(); best.result.from = From::Phone;
  std::vector<std::string> shut; auto look = [&](const std::vector<std::string>& v, int tmo) { for (auto& h : open_doors(v, tmo, &shut)) { auto r = fetch_phone(h, secret, now - 6 * 60 * kMinute, now, 5'000); if (has_data(r.status) || r.status == FetchStatus::Denied) { best.address = phone_address(h); best.result = std::move(r); return true; } } return false; };
  if (look(hosts, 1'500)) return best; best.shut = best.door && !shut.empty(); if (everywhere) look(neighbours(), 900); return best;
}
