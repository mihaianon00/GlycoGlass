// SPDX-License-Identifier: GPL-3.0-only
#include "guard/history.h"
#include "core/fetch_types.h"
#include "core/runtime.h"
#include <algorithm>
#include <chrono>
#include <format>
#include <fstream>
#include <map>
namespace fs = std::filesystem;
static constexpr int64_t kDay = 86'400'000;
static std::string month_of(int64_t ms) { using namespace std::chrono; return std::format("{:%Y-%m}", floor<days>(sys_time<milliseconds>(milliseconds(ms)))); }
static void tidy(std::vector<Reading>& v) {
  std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.t_ms < b.t_ms; });
  v.erase(std::unique(v.begin(), v.end(), [](auto& a, auto& b) { return a.t_ms == b.t_ms; }), v.end());
}
static int64_t limit(int64_t now) { return (now ? now : utc_now_ms()) + kFuture; }
History::History(fs::path d, int64_t now) : dir_(std::move(d)) {
  const int64_t end = limit(now); auto newest = month_of(end);
  std::error_code e; fs::create_directories(dir_, e); std::vector<fs::path> f; for (auto& x : fs::directory_iterator(dir_, e)) if (x.path().extension() == ".csv" && x.path().stem().string() <= newest) f.push_back(x.path());
  std::sort(f.begin(), f.end()); for (size_t i = f.size() > 2 ? f.size() - 2 : 0; i < f.size(); ++i) { auto v = read_file(f[i]); mem_.insert(mem_.end(), v.begin(), v.end()); }
  std::erase_if(mem_, [&](auto& r) { return r.t_ms > end; }); tidy(mem_); trim();
}
std::vector<Reading> History::read_file(const fs::path& p) const {
  std::vector<Reading> r; std::ifstream f(p); std::string l;
  while (std::getline(f, l)) { long long t; int g, d; char x; if (sscanf_s(l.c_str(), "%lld,%d,%d%c", &t, &g, &d, &x, 1u) >= 3 && t > 0 && g >= 13 && g <= 600 && d >= 0 && d <= int(Trend::Unknown)) r.push_back({t, g, Trend(d)}); }
  return r;
}
void History::clear() { mem_.clear(); std::error_code e; std::vector<fs::path> v; for (auto& x : fs::directory_iterator(dir_, e)) if (x.path().extension() == ".csv") v.push_back(x.path()); for (auto& x : v) fs::remove(x, e); }
void History::trim() {
  if (mem_.empty()) return; int64_t from = mem_.back().t_ms - 26 * 3'600'000ll;
  mem_.erase(mem_.begin(), std::lower_bound(mem_.begin(), mem_.end(), from, [](auto& r, int64_t t) { return r.t_ms < t; })); mem_.shrink_to_fit();
}
void History::add(std::span<const Reading> in, int64_t now) {
  std::map<std::string, std::vector<Reading>> by; const int64_t end = limit(now);
  for (auto& r : in) { if (r.t_ms > end) continue; bool known = std::binary_search(mem_.begin(), mem_.end(), r, [](auto& a, auto& b) { return a.t_ms < b.t_ms; }); if (!known) by[month_of(r.t_ms)].push_back(r); }
  if (by.empty()) return; { std::error_code e; fs::create_directories(dir_, e); }
  int64_t mem_from = mem_.empty() ? INT64_MAX : mem_.front().t_ms;
  for (auto& [m, v] : by) {
    auto p = dir_ / (m + ".csv"); tidy(v);
    if (v.front().t_ms < mem_from && fs::exists(p)) { auto old = read_file(p); tidy(old); std::erase_if(v, [&](auto& r) { return std::binary_search(old.begin(), old.end(), r, [](auto& a, auto& b) { return a.t_ms < b.t_ms; }); }); }
    bool cut = false; if (std::ifstream f(p, std::ios::binary | std::ios::ate); f && f.tellg() > 0) { f.seekg(-1, std::ios::end); cut = f.get() != '\n'; }
    std::ofstream f(p, std::ios::app | std::ios::binary); if (cut) f << '\n';  // o linie tăiată de o oprire bruscă nu strică următoarea
    for (auto& r : v) f << std::format("{},{},{}\n", r.t_ms, r.mgdl, int(r.trend));
    mem_.insert(mem_.end(), v.begin(), v.end());
  }
  tidy(mem_); trim();
  auto oldest = month_of(std::min(mem_.back().t_ms, end) - 90 * kDay); std::error_code e; std::vector<fs::path> del;
  for (auto& x : fs::directory_iterator(dir_, e)) if (x.path().extension() == ".csv" && x.path().stem().string() < oldest) del.push_back(x.path());
  for (auto& x : del) fs::remove(x, e);
}
std::vector<Reading> History::since(int64_t ms) const {
  std::vector<Reading> r;
  if (!mem_.empty() && ms >= mem_.back().t_ms - 26 * 3'600'000ll) r = mem_;
  else { auto from = month_of(std::max<int64_t>(ms, 0)); std::error_code e; for (auto& x : fs::directory_iterator(dir_, e)) if (x.path().extension() == ".csv" && x.path().stem().string() >= from) { auto v = read_file(x.path()); r.insert(r.end(), v.begin(), v.end()); } tidy(r); }
  std::erase_if(r, [&](auto& x) { return x.t_ms < ms; }); return r;
}
