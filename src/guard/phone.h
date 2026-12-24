// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/fetch_types.h"
#include <optional>
#include <string>
#include <string_view>
#include <vector>
// Glicemia direct de la telefon, fără internet. xDrip+, Glucy/Juggluco și GlucoDataHandler au în ele același mic server, făcut pentru ceasuri:
// portul 17580. Laptopul ajunge la el prin Bluetooth (rețeaua personală a telefonului), prin hotspot sau prin același Wi-Fi.
// Legătura nu e criptată de noi, așa că programul vorbește astfel numai cu adrese din casă, niciodată cu una din internet.
inline constexpr int kPhonePort = 17580; inline constexpr const wchar_t* kPhoneSlot = L"telefon";
bool near_host(std::string_view host);                     // 10.x, 172.16-31.x, 192.168.x, 169.254.x
std::string phone_address(std::string_view text);          // „192.168.44.1” devine adresa întreagă, cu portul telefonului; gol = nu e o adresă din casă
enum class Road { Bluetooth, Cable, Wifi };
struct Near { std::string host; Road way = Road::Wifi; bool operator==(const Near&) const = default; };
std::vector<Near> near_doors();                            // cine ne dă rețeaua: prin Bluetooth, prin cablul USB, apoi prin Wi-Fi (telefonul ca hotspot)
std::vector<std::string> open_doors(const std::vector<std::string>& hosts, int timeout_ms, std::vector<std::string>* shut = nullptr);  // cei care răspund la portul telefonului; shut: aparatul e acolo, dar portul e închis
std::vector<std::string> neighbours();                     // toate adresele din rețeaua de acasă; numai când omul apasă „Caută”
FetchResult fetch_phone(const std::string& address, std::string_view secret, int64_t since_ms, int64_t now_ms, int timeout_ms);
struct PhoneFound { std::string address; FetchResult result; bool door = false, shut = false, net = true; };  // de ce nu merge: door, laptopul e legat de telefon; shut, telefonul răspunde dar serverul lui nu; net, laptopul e pe o rețea
 PhoneFound find_phone(std::string_view secret, bool everywhere);  // durează câteva secunde
void parse_pebble(std::string_view, FetchResult&, uint64_t tick);  // ora telefonului, insulina activă, carbohidrații
