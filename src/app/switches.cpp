// SPDX-License-Identifier: GPL-3.0-only
#include "app/switches.h"
#include <winrt/Windows.Devices.Radios.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
using namespace winrt::Windows::Devices::Radios;
template <class F> static void each(F f) { try { winrt::init_apartment(winrt::apartment_type::multi_threaded); } catch (winrt::hresult_error const&) {} try { if (Radio::RequestAccessAsync().get() != RadioAccessStatus::Allowed) return; for (auto const& r : Radio::GetRadiosAsync().get()) f(r); } catch (winrt::hresult_error const&) {} }
RadioStates read_radios() { RadioStates s; each([&](Radio const& r) { int v = r.State() == RadioState::On ? 1 : r.State() == RadioState::Off ? 0 : -1; if (r.Kind() == RadioKind::WiFi) s.wifi = v; else if (r.Kind() == RadioKind::Bluetooth) s.bluetooth = v; }); return s; }
bool set_radio(RadioKey k, bool on) { bool ok = false; each([&](Radio const& r) { if (r.Kind() == (k == RadioKey::Wifi ? RadioKind::WiFi : RadioKind::Bluetooth)) ok = r.SetStateAsync(on ? RadioState::On : RadioState::Off).get() == RadioAccessStatus::Allowed; }); return ok; }
