// SPDX-License-Identifier: GPL-3.0-only
#include "app/holo.h"
#include "ui/palette.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include <algorithm>
#include <cmath>
#include <format>
#include <thread>
static constexpr float kSpan = 256.f / 360;  // inelul are 256 de grade, deschis jos
void cut_corners(std::vector<uint32_t>& px, int stride, RectI r, int cut) {
  int rows = stride > 0 ? int(px.size() / size_t(stride)) : 0; auto fade = [&](int x, int y, float a) { if (x < 0 || y < 0 || x >= stride || y >= rows) return; auto& p = px[size_t(y) * stride + x]; uint32_t o = 0; for (int b = 0; b < 32; b += 8) o |= uint32_t((p >> b & 255) * a) << b; p = o; };
  for (int y = 0; y < cut; ++y) for (int x = 0; x + y <= cut; ++x) { float a = std::clamp(float(x + y - cut) + 1.f, 0.f, 1.f); fade(r.x + x, r.y + y, a); fade(r.x + r.w - 1 - x, r.y + r.h - 1 - y, a); }
}
void draw_frame(Canvas& c, RectF r, const Theme& t, float k) {
  float x = r.x + .5f, y = r.y + .5f, X = r.x + r.w - .5f, Y = r.y + r.h - .5f; c.shape(std::format("M{} {}H{}V{}L{} {}H{}V{}Z", x + k, y, X, Y - k, X - k, Y, x, y + k), 0, with_alpha(t.accent, .42f), 1); float n = std::min(r.w * .34f, 170.f);
  c.line({x + k, y + 1}, {x + k + n, y + 1}, with_alpha(t.accent, .22f), 6); c.line({x + k, y + 1}, {x + k + n, y + 1}, t.accent, 2.2f); c.line({X - k, Y - 1}, {X - k - n * .8f, Y - 1}, with_alpha(t.second, .25f), 6); c.line({X - k, Y - 1}, {X - k - n * .8f, Y - 1}, t.second, 2.2f);
}
float ring_part(int v, int lo, int hi) { auto k = [](float x, float a, float b) { return std::clamp((x - a) / std::max(1.f, b - a), 0.f, 1.f); }; float f = float(v); return v <= lo ? .16f * k(f, 40, float(lo)) : v <= hi ? .16f + .50f * k(f, float(lo), float(hi)) : .66f + .34f * k(f, float(hi), 400); }
static uint32_t blend(uint32_t a, uint32_t b, float k) { uint32_t r = 0; for (int s = 0; s < 32; s += 8) r |= uint32_t(float(a >> s & 255) * (1 - k) + float(b >> s & 255) * k + .5f) << s; return r; }
static void fit(Canvas& c, const std::wstring& t, RectF r, TextStyle st) { while (st.size > 9 && c.measure(t, st) > r.w) st.size *= .94f; c.text(t, r, st); }
std::wstring static spaced(const std::wstring& s) { std::wstring r; for (wchar_t x : s) { if (!r.empty()) r += L'\u2009'; r += x; } return r; }
void draw_ring(Canvas& c, RectF r, const Snapshot& s, const Settings& set, const Theme& t, Look l, int64_t now) {
  float S = std::min(r.w, r.h), u = S / 600; Pt m{r.x + r.w / 2, r.y + r.h / 2}; auto g = glance(s, set, t, l.guard_lost, l.hidden, now); uint32_t line = t.accent; auto on = [&](float deg, float rad) { float a = deg * .0174532925f; return Pt{m.x + rad * u * std::sin(a), m.y - rad * u * std::cos(a)}; };
  c.circle(m, 298 * u, 0x040A13B8); c.glow(m, 292 * u, with_alpha(line, .13f)); c.ring(m, 298 * u, with_alpha(line, .16f), 1); c.ring(m, 268 * u, with_alpha(line, .30f), 1); c.ring(m, 176 * u, with_alpha(line, .34f), 1);
  for (int i = 0; i < 120; ++i) { bool big = i % 10 == 0; c.line(on(i * 3.f, 246), on(i * 3.f, big ? 264.f : 257.f), with_alpha(line, big ? .80f : .30f), std::max(1.f, 1.5f * u)); }
  struct Arc { float from, to; uint32_t col; } deco[] = {{-60, -22, line}, {22, 60, t.second}, {140, 176, line}, {184, 220, t.second}}; for (auto& d : deco) for (int k = 0; k < 2; ++k) c.arc(m, 284 * u, std::fmod(d.from + 360, 360.f) / 360, (d.to - d.from) / 360, k ? d.col : with_alpha(d.col, .20f), (k ? 4 : 12) * u);
  // pe inel: zona de sub țintă, ținta, zona de peste țintă
  float start = 1 - kSpan / 2, w = 13 * u; auto arc = [&](float a, float b, uint32_t col, float wide) { if (b > a) c.arc(m, 212 * u, std::fmod(start + a * kSpan, 1.f), (b - a) * kSpan, col, wide); }; arc(0, .155f, with_alpha(t.low, .42f), w); arc(.165f, .655f, with_alpha(t.ok, .26f), w); arc(.665f, 1, with_alpha(t.high, .34f), w);
  bool have = !g.none && !g.struck && !l.hidden && !s.last24h.empty(); if (have) {
    int v = s.last24h.back().mgdl; float p = ring_part(v, set.target_lo, set.target_hi); bool ok = v >= set.target_lo && v <= set.target_hi; arc(0, p, with_alpha(ok ? line : g.color, .16f), w * 2.5f); int n = std::max(1, int(p * 64)); for (int i = 0; i < n; ++i) arc(p * i / n, std::min(p, p * (i + 1) / n + .004f), ok ? blend(t.second, line, float(i) / 63 / std::max(.3f, p)) : g.color, w);
    auto q = on(-128 + 256 * p, 212); c.glow(q, 30 * u, with_alpha(ok ? line : g.color, .75f)); c.circle(q, 11.5f * u, 0xFFFFFFFF); }
  c.text(spaced(ro::kRingTitle), {m.x - 150 * u, m.y - 124 * u, 300 * u, 24 * u}, {14.5f * u, line, 700, Align::Center});
  if (g.none) fit(c, g.value, {m.x - 150 * u, m.y - 60 * u, 300 * u, 90 * u}, {46 * u, t.ink, 700, Align::Center}); else {
    TextStyle v{120 * u, g.color, 750}; v.strike = g.struck; float a = g.trend >= 0 ? 74 * u : 0, wide = c.measure(g.value, v); while (wide + a > 318 * u && v.size > 20 * u) { v.size *= .95f; wide = c.measure(g.value, v); } float x = m.x - (wide + a) / 2; c.glow({x + wide / 2, m.y - 24 * u}, 130 * u, with_alpha(g.color, .20f)); c.text(g.value, {x, m.y - 104 * u, wide + 6, 152 * u}, v); if (a > 0) draw_arrow(c, {x + wide + 48 * u, m.y - 20 * u}, 54 * u, g.trend, g.color); }
  auto d = piece_text(PieceKind::Delta, s, set, now); std::wstring one; if (have && s.delta) one = d.main + L" · " + d.label; if (!g.age.empty()) one += (one.empty() ? L"" : L" · ") + fill(ro::kAgo, g.age); if (!one.empty()) fit(c, one, {m.x - 160 * u, m.y + 52 * u, 320 * u, 28 * u}, {18 * u, t.ink, 600, Align::Center});
  auto p15 = piece_text(PieceKind::Predict15, s, set, now); std::wstring two = !g.warn.empty() ? g.warn : have && s.predict ? p15.main + L" " + p15.label : L""; if (!two.empty()) fit(c, two, {m.x - 150 * u, m.y + 82 * u, 300 * u, 26 * u}, {(g.warn.empty() ? 15.5f : 19.f) * u, g.warn.empty() ? with_alpha(t.ink, .80f) : t.high, g.warn.empty() ? 550 : 750, Align::Center});
}
void draw_state(Canvas& c, RectF r, const SysInfo& s, const Theme& t) {
  struct Row { const wchar_t* name; int v; uint32_t col; }; std::vector<Row> v; if (s.cpu >= 0) v.push_back({ro::kCpuWord, s.cpu, t.neon ? t.accent : t.accent2}); if (s.mem >= 0) v.push_back({ro::kMemWord, s.mem, 0xA78BFAFF}); if (s.battery >= 0) v.push_back({s.charging ? ro::kChargingShort : ro::kBattery, s.battery, s.battery <= 20 && !s.charging ? t.low : t.ok}); if (s.volume >= 0) v.push_back({ro::kSoundWord, s.muted ? 0 : s.volume, t.neon ? t.accent : t.accent2});
  if (v.empty()) { c.text(ro::kNA, r, {14, with_alpha(t.ink, .8f), 600, Align::Center}); return; } float h = r.h / float(v.size()), z = std::clamp(h * .30f, 10.f, 15.f); for (size_t i = 0; i < v.size(); ++i) {
    float y = r.y + float(i) * h; c.text(v[i].name, {r.x, y, r.w - 60, h * .56f}, {z, t.ink, 550}); c.text(std::to_wstring(v[i].v) + L"%", {r.x + r.w - 70, y, 70, h * .56f}, {z, t.ink, 750, Align::Right}); float by = y + h * .60f, bh = std::clamp(h * .17f, 4.f, 9.f);
    if (!t.neon) { c.fill({r.x, by, r.w, bh}, bh / 2, with_alpha(t.ink, .18f)); if (v[i].v > 0) c.fill({r.x, by, std::max(bh, r.w * std::min(v[i].v, 100) / 100.f), bh}, bh / 2, v[i].col); continue; } int n = std::clamp(int(r.w / 11), 6, 60); float cw = (r.w + 3) / float(n); int full = int(std::lround(n * std::min(v[i].v, 100) / 100.f)); for (int k = 0; k < n; ++k) c.fill({r.x + float(k) * cw, by, cw - 3, bh}, 0, k < full ? v[i].col : with_alpha(t.ink, .13f)); }
}
void draw_notes(Canvas& c, RectF r, const Notices* v, const Theme& t, bool hidden, int64_t now) {
  if (!v || v->empty()) { c.text(v ? ro::kNoticesNone : ro::kNoticesOff, {r.x, r.y, r.w, std::min(r.h, 30.f)}, {13.5f, with_alpha(t.ink, .78f), 500}); return; } int n = std::max(1, std::min(int(v->size()), int(r.h / 46))); float h = std::min(54.f, r.h / float(n)); static const uint32_t mark[] = {t.accent, t.second};
  for (int i = 0; i < n; ++i) { auto& q = (*v)[size_t(i)]; float y = r.y + float(i) * h; c.fill({r.x, y + 3, 2.4f, h - 10}, 1, t.neon ? mark[i % 2] : t.ok); c.text(hidden ? ro::kHidden : q.title, {r.x + 12, y, r.w - 70, h * .46f}, {13.5f, t.ink, 700}); c.text(notice_time(q.ms, now), {r.x + r.w - 60, y, 60, h * .46f}, {11.5f, with_alpha(t.ink, .74f), 500, Align::Right}); c.text(hidden ? ro::kHidden : q.text, {r.x + 12, y + h * .42f, r.w - 14, h * .42f}, {12.5f, with_alpha(t.ink, .84f), 500}); }
}
std::vector<uint32_t> draw_space(int W, int H) {
  std::vector<uint32_t> out(size_t(W) * H); auto part = [&](int y0, int y1) { for (int y = y0; y < y1; ++y) { uint32_t q = uint32_t(y) * 7919 + 17; for (int x = 0; x < W; ++x) {
    float u = (float(x) / W - .5f) * 1.6f, v = float(y) / H - .45f, d = std::sqrt(u * u + v * v), a = std::exp(-d * d * 5.5f), b = std::exp(-((u + .75f) * (u + .75f) + (v - .55f) * (v - .55f)) * 3.2f), e = std::exp(-((u - .8f) * (u - .8f) + (v + .45f) * (v + .45f)) * 4.f); float col[3] = {8 + 34 * a + 26 * b + 22 * e, 4 + 24 * a + 4 * b + 12 * e, 2 + 6 * a + 14 * b + 5 * e}; uint32_t p = 0xFF000000; for (int k = 0; k < 3; ++k) { q = q * 1664525 + 1013904223; p |= uint32_t(std::clamp(col[k] + float(q >> 16) / 65536 - .5f + .5f, 0.f, 255.f)) << k * 8; } out[size_t(y) * W + x] = p; } } };
  int n = W < 400 ? 1 : std::clamp(int(std::thread::hardware_concurrency()) / 2, 1, 8); std::vector<std::thread> th; for (int i = 0; i < n; ++i) th.emplace_back(part, H * i / n, H * (i + 1) / n); for (auto& x : th) x.join(); tone_pixels(out, W, H);
  Canvas c(W, H, H / 960.f, L"Segoe UI", out.data()); uint32_t q = 4242; auto next = [&] { q = q * 1664525 + 1013904223; return float(q >> 12) / 1048576.f; }; for (int i = 0; i < 260; ++i) { Pt at{next() * c.w(), next() * c.h()}; float k = next(), s = .5f + k * k * 1.1f; c.circle(at, s, with_alpha(next() < .25f ? 0xBFE9FFFF : 0xFFFFFFFF, .22f + .62f * next())); if (k > .975f) c.glow(at, 6, 0x9FE8FF3C); }
  auto v = c.pixels(); for (auto& p : v) p |= 0xFF000000; return v;
}
