// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cmath>
#include <windows.h>
#undef GetObject  // macro din wingdi.h, se bate cap în cap cu JsonValue::GetObject
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <optional>
#include <string>
#include <string_view>
namespace js {
using namespace winrt::Windows::Data::Json;
// TryParse ar trebui doar să spună „nu”, dar la un număr imposibil („1e999”) aruncă. Prindem aici, ca niciun text primit să nu oprească programul.
template <class T> std::optional<T> parsed(std::string_view s) { T v{nullptr}; if (s.empty()) return {}; try { if (T::TryParse(winrt::to_hstring(s), v)) return v; } catch (const winrt::hresult_error&) {} return {}; }
inline std::optional<JsonObject> object(std::string_view s) { return parsed<JsonObject>(s); }
inline std::optional<JsonArray> array(std::string_view s) { return parsed<JsonArray>(s); }
inline bool is(const JsonObject& o, const wchar_t* k, JsonValueType t) { return o.HasKey(k) && o.GetNamedValue(k).ValueType() == t; }
inline std::optional<double> number(const IJsonValue& v) { try { double d = v.GetNumber(); if (std::isfinite(d)) return d; } catch (const winrt::hresult_error&) {} return {}; }
inline std::optional<double> num(const JsonObject& o, const wchar_t* k) { if (!is(o, k, JsonValueType::Number)) return {}; return number(o.GetNamedValue(k)); }
inline std::optional<bool> boolean(const JsonObject& o, const wchar_t* k) { if (!is(o, k, JsonValueType::Boolean)) return {}; return o.GetNamedBoolean(k); }
inline std::optional<std::string> str(const JsonObject& o, const wchar_t* k) { if (!is(o, k, JsonValueType::String)) return {}; return winrt::to_string(o.GetNamedString(k)); }
inline std::optional<JsonObject> obj(const JsonObject& o, const wchar_t* k) { if (!is(o, k, JsonValueType::Object)) return {}; return o.GetNamedObject(k); }
inline std::optional<JsonArray> arr(const JsonObject& o, const wchar_t* k) { if (!is(o, k, JsonValueType::Array)) return {}; return o.GetNamedArray(k); }
inline JsonValue n(double v) { return JsonValue::CreateNumberValue(v); }
inline JsonValue b(bool v) { return JsonValue::CreateBooleanValue(v); }
inline JsonValue s(std::string_view v) { return JsonValue::CreateStringValue(winrt::to_hstring(v)); }
inline std::string text(const IJsonValue& v) { return winrt::to_string(v.Stringify()); }
}  // namespace js
