// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/desk_shell.h"
#include "app/notices.h"
#include "app/switches.h"
// Partea Windows care cere multă memorie (notificări, Wi-Fi, Bluetooth) rulează într-un proces scurt: app.exe --stare. Răspunde pe o conductă, nu pe disc.
int state_helper(int argc, wchar_t** argv);
std::optional<Notices> ask_notices(); void ask_drop(const std::vector<uint32_t>&); RadioStates ask_radios(); bool ask_radio(RadioKey, bool on); std::optional<DeskRead> ask_desk();  // așteaptă ajutorul: de pe alt fir
