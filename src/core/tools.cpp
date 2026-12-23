// SPDX-License-Identifier: GPL-3.0-only
#include "core/clip_store.h"
#include "core/focus_timer.h"
#include "core/shelf.h"
#include "core/json.h"
#include <algorithm>
#include <fstream>
#include <sstream>
static std::wstring trimmed(const std::wstring& s) { auto a = s.find_first_not_of(L" \t\r\n"), b = s.find_last_not_of(L" \t\r\n"); return a == s.npos ? L"" : s.substr(a, b - a + 1); }
static ClipItem classify(std::wstring s) {
  auto t = trimmed(s); ClipItem i{std::move(s), ClipKind::Text}; bool one = t.find_first_of(L" \t\r\n") == t.npos; if (one && (t.starts_with(L"https://") || t.starts_with(L"http://") || t.starts_with(L"www."))) i.kind = ClipKind::Link;
  if (t.size() == 4 && t[0] == L'#') t = std::wstring(L"#") + t[1] + t[1] + t[2] + t[2] + t[3] + t[3]; if (t.size() == 7 && t[0] == L'#' && t.find_first_not_of(L"0123456789abcdefABCDEF", 1) == t.npos) { i.kind = ClipKind::Color; i.color = uint32_t(wcstoul(t.c_str() + 1, nullptr, 16)) << 8 | 255; } return i;
}
bool ClipStore::add(std::wstring s) {
  if (s.size() > kMaxChars || trimmed(s).empty()) return false; std::erase_if(v_, [&](auto& x) { return x.text == s; }); v_.push_front(classify(std::move(s))); while (v_.size() > kMax) { SecureZeroMemory(v_.back().text.data(), v_.back().text.size() * 2); v_.pop_back(); } return true;
}
void ClipStore::remove(size_t i) { if (i < v_.size()) v_.erase(v_.begin() + ptrdiff_t(i)); }
void ClipStore::clear() { for (auto& x : v_) SecureZeroMemory(x.text.data(), x.text.size() * 2); v_.clear(); }
bool clip_private(const std::vector<std::wstring>& f, std::optional<unsigned> ok) { if (ok && *ok == 0) return true; return std::any_of(f.begin(), f.end(), [](auto& x) { return x == L"ExcludeClipboardContentFromMonitorProcessing" || x == L"Clipboard Viewer Ignore"; }); }
std::wstring clip_line(const std::wstring& s, size_t max) { std::wstring r; bool gap = false; for (wchar_t c : s) { if (iswspace(c)) { gap = !r.empty(); continue; } if (gap) { r += L' '; gap = false; if (r.size() >= max) break; } r += c; if (r.size() >= max) break; } return r; }

void FocusTimer::minutes(int m) { m = std::clamp(m, 5, 120); int64_t d = int64_t(m - min_) * 60'000; if (end_) end_ += d; else if (left_) left_ = std::max<int64_t>(1, left_ + d); min_ = m; }
void FocusTimer::toggle(int64_t now) { if (end_) { left_ = std::max<int64_t>(1, end_ - now); end_ = 0; } else { end_ = now + (left_ ? left_ : min_ * 60'000ll); left_ = 0; } }
void FocusTimer::reset() { end_ = left_ = 0; }
int64_t FocusTimer::left(int64_t now) const { return end_ ? std::max<int64_t>(0, end_ - now) : left_ ? left_ : min_ * 60'000ll; }
double FocusTimer::part(int64_t now) const { return std::clamp(double(left(now)) / (min_ * 60'000.0), 0.0, 1.0); }
bool FocusTimer::finished(int64_t now) { if (!end_ || now < end_) return false; reset(); return true; }

void Shelf::load() { v_.clear(); std::ifstream f(file_, std::ios::binary); std::stringstream s; s << f.rdbuf(); if (auto a = js::array(s.str())) for (auto const& x : *a) if (x.ValueType() == js::JsonValueType::String && v_.size() < kMax) v_.push_back(std::wstring(x.GetString())); }
void Shelf::save() const { js::JsonArray a; for (auto& x : v_) a.Append(js::JsonValue::CreateStringValue(x)); std::error_code e; std::filesystem::create_directories(file_.parent_path(), e); std::ofstream(file_, std::ios::binary | std::ios::trunc) << js::text(a); }
bool Shelf::add(const std::vector<std::wstring>& p) { size_t n = v_.size(); for (auto& x : p) if (v_.size() < kMax && !x.empty() && std::find(v_.begin(), v_.end(), x) == v_.end()) v_.push_back(x); if (v_.size() == n) return false; save(); return true; }
void Shelf::remove(size_t i) { if (i < v_.size()) { v_.erase(v_.begin() + ptrdiff_t(i)); save(); } }
void Shelf::clear() { v_.clear(); save(); }
