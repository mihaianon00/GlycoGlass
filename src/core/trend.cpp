// SPDX-License-Identifier: GPL-3.0-only
#include "core/trend.h"
#include <algorithm>
#include <cmath>

static std::span<const Reading> tail(std::span<const Reading> h, int window_min) {
  if (h.empty()) return h;
  size_t i = h.size() - 1;
  while (i > 0 && h[i].t_ms - h[i - 1].t_ms <= 15 * kMinute && h.back().t_ms - h[i - 1].t_ms <= window_min * kMinute) --i;
  return h.subspan(i);
}
struct Line { double slope, at_last; };
static std::optional<Line> fit(std::span<const Reading> h) {
  if (h.size() < 3) return {};
  double n = double(h.size()), sx = 0, sy = 0, sxx = 0, sxy = 0;
  for (auto& r : h) { double x = double(r.t_ms - h.back().t_ms) / kMinute, y = r.mgdl; sx += x; sy += y; sxx += x * x; sxy += x * y; }
  double d = n * sxx - sx * sx;
  if (std::fabs(d) < 1e-9) return {};
  double k = (n * sxy - sx * sy) / d;
  return Line{k, (sy - k * sx) / n};
}
std::optional<int> delta5(std::span<const Reading> h) {
  std::optional<int> r; double best = 1e18;
  for (size_t i = h.size(); i-- > 1;) {
    double m = double(h.back().t_ms - h[i - 1].t_ms) / kMinute;
    if (m > 7.5) break;
    if (m >= 2.5 && std::fabs(m - 5) < best) { best = std::fabs(m - 5); r = h.back().mgdl - h[i - 1].mgdl; }
  }
  return r;
}
std::optional<double> slope_per_min(std::span<const Reading> h, int window_min) {
  auto l = fit(tail(h, window_min)); if (!l) return {}; return l->slope;
}
std::optional<int> predict15(std::span<const Reading> h) {
  auto l = fit(tail(h, 20)); if (!l) return {};
  return int(std::lround(std::clamp(l->at_last + 15 * l->slope, 20.0, 500.0)));
}
std::optional<DayStats> day_stats(std::span<const Reading> h, int lo, int hi) {
  if (h.empty()) return {};
  double in = 0, up = 0, dn = 0, sum = 0, n = double(h.size());
  for (auto& r : h) { sum += r.mgdl; (r.mgdl < lo ? dn : r.mgdl > hi ? up : in) += 1; }
  auto p = [&](double v) { return int(std::lround(100 * v / n)); };
  return DayStats{p(in), p(up), p(dn), int(std::lround(sum / n))};
}
