// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>
// Împerecherea cu telefonul prin Bluetooth, cu funcțiile obișnuite ale Windows. Un telefon Android se lasă văzut numai cât are deschis ecranul lui Bluetooth.
struct BtPhone { uint64_t addr = 0; std::wstring name; bool paired = false; bool operator==(const BtPhone&) const = default; };
enum class BtResult { Paired, NoRadio, Refused, Failed };
std::vector<BtPhone> bt_look(bool ask, bool* radio = nullptr);  // numai telefoane; ask: caută în jur, circa 7 secunde
BtResult bt_pair(uint64_t addr, const std::function<bool(const std::wstring& code)>& same);  // same: omul spune dacă e același cod pe telefon
bool bt_network(uint64_t addr);  // pornește serviciul de rețea al telefonului; merge numai cu „Tethering prin Bluetooth” pornit pe el
