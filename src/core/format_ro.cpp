// SPDX-License-Identifier: GPL-3.0-only
#include "core/format_ro.h"
#include "core/language.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <format>
std::wstring minutes_text(int64_t ms) {
  int64_t m = std::max<int64_t>(0, ms / kMinute);
  if (m < 60) return std::format(L"{} min", m);
  if (m < 1440) return std::format(L"{} h", m / 60);
  return speak_english() ? std::format(L"{} d {} h", m / 1440, m % 1440 / 60) : std::format(L"{} z {} h", m / 1440, m % 1440 / 60);
}
std::wstring delta_text(int d, bool mmol) {
  auto v = format_value(std::abs(d), mmol); bool zero = d == 0 || v == L"0,0" || v == L"0.0";
  return (zero ? L"" : d > 0 ? L"+" : L"−") + v;
}
std::wstring number_ro(double v, int dec) {
  auto s = std::format(L"{:.{}f}", v, dec);
  if (s.find(L'.') != s.npos) { while (s.back() == L'0') s.pop_back(); if (s.back() == L'.') s.pop_back(); }
  std::replace(s.begin(), s.end(), L'.', decimal_sign()); if (s == L"-0") s = L"0"; return s;
}
std::wstring wide(const std::string& s) { std::wstring w(s.size(), 0); w.resize(size_t(MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), int(w.size())))); return w; }
std::string narrow(const std::wstring& w) { std::string s(w.size() * 3, 0); s.resize(size_t(WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), int(s.size()), nullptr, nullptr))); return s; }
