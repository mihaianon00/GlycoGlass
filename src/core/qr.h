// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
#include <vector>
// Codul pe care îl scanează îngrijitorul cu telefonul. Mărime fixă (37 x 37), până la 106 litere.
inline constexpr int kQrSide = 37; std::vector<bool> qr_code(const std::string& text);  // gol dacă textul e prea lung; true = pătrat negru
std::string qr_read(const std::vector<bool>&);  // citit înapoi, pentru probe
