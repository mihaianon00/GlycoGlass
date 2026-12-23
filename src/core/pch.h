// SPDX-License-Identifier: GPL-3.0-only
#pragma once
// Antete mari, compilate o singură dată ca să meargă construirea mai repede.
#include <windows.h>
#include <unknwn.h>
#undef small      // rpcndr.h îl face „char”
#undef GetObject  // altfel strică JsonValue::GetObject
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <format>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
