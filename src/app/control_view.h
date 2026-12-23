// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/live.h"
#include "core/settings.h"
#include "ui/panel.h"
// Centrul de comandă: rețea, sunet, lumină, consum și notificări, într-un singur panou deschis din bară.
struct ControlState { int brightness = -1; bool ask_wifi = false; };  // ask_wifi: fără internet nu mai vine glicemia, deci întrebăm
struct ControlActions { std::function<void(RadioKey, bool on)> radio; std::function<void(const wchar_t*)> uri; std::function<void(int)> volume, brightness, open_notice, drop_notice; std::function<void()> mute, awake, clear_notices, settings, gallery, keep_wifi, cut_wifi; };
struct ControlData { const Live& live; const Settings& set; const ControlState& st; };
inline constexpr float kControlW = 352; inline constexpr size_t kNoticesShown = 4;
SIZE control_size(const ControlData&);  // unități logice
void build_control(Ui&, const ControlData&, const ControlActions&);
bool wifi_needs_ask(const SysInfo&, RadioKey, bool on);
