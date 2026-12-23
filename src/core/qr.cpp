// SPDX-License-Identifier: GPL-3.0-only
#include "core/qr.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
// QR versiunea 5, corecție L: 108 octeți de date și 26 de corecție, într-un singur bloc.
static constexpr int kData = 108, kEcc = 26;
static uint8_t mul(uint8_t a, uint8_t b) { int r = 0; for (int i = 7; i >= 0; --i) { r = (r << 1) ^ ((r >> 7) * 0x11D); r ^= ((b >> i) & 1) * a; } return uint8_t(r); }
static std::array<uint8_t, kEcc> correction(const std::vector<uint8_t>& d) {
  std::array<uint8_t, kEcc> g{}, r{}; g[kEcc - 1] = 1; uint8_t root = 1; for (int i = 0; i < kEcc; ++i) { for (int j = 0; j < kEcc; ++j) { g[size_t(j)] = mul(g[size_t(j)], root); if (j + 1 < kEcc) g[size_t(j)] ^= g[size_t(j + 1)]; } root = mul(root, 2); }
  for (auto b : d) { uint8_t f = uint8_t(b ^ r[0]); for (int i = 0; i + 1 < kEcc; ++i) r[size_t(i)] = r[size_t(i + 1)]; r[kEcc - 1] = 0; for (int i = 0; i < kEcc; ++i) r[size_t(i)] ^= mul(g[size_t(i)], f); } return r; }
struct Grid { std::vector<bool> on = std::vector<bool>(kQrSide * kQrSide), fixed = std::vector<bool>(kQrSide * kQrSide); void set(int x, int y, bool v) { on[size_t(y * kQrSide + x)] = v; fixed[size_t(y * kQrSide + x)] = true; } };
static Grid frame() {
  Grid g; for (int i = 0; i < kQrSide; ++i) { g.set(6, i, i % 2 == 0); g.set(i, 6, i % 2 == 0); }
  auto finder = [&](int cx, int cy) { for (int y = -4; y <= 4; ++y) for (int x = -4; x <= 4; ++x) { int d = std::max(std::abs(x), std::abs(y)), px = cx + x, py = cy + y; if (px >= 0 && py >= 0 && px < kQrSide && py < kQrSide) g.set(px, py, d != 2 && d != 4); } }; finder(3, 3); finder(kQrSide - 4, 3); finder(3, kQrSide - 4);
  for (int y = -2; y <= 2; ++y) for (int x = -2; x <= 2; ++x) g.set(30 + x, 30 + y, std::max(std::abs(x), std::abs(y)) != 1);
  int data = 1 << 3 | 0, rem = data; for (int i = 0; i < 10; ++i) rem = (rem << 1) ^ ((rem >> 9) * 0x537); int bits = (data << 10 | rem) ^ 0x5412; auto bit = [&](int i) { return (bits >> i & 1) != 0; };  // corecție L, masca 0
  for (int i = 0; i <= 5; ++i) g.set(8, i, bit(i)); g.set(8, 7, bit(6)); g.set(8, 8, bit(7)); g.set(7, 8, bit(8)); for (int i = 9; i < 15; ++i) g.set(14 - i, 8, bit(i)); for (int i = 0; i < 8; ++i) g.set(kQrSide - 1 - i, 8, bit(i)); for (int i = 8; i < 15; ++i) g.set(8, kQrSide - 15 + i, bit(i)); g.set(8, kQrSide - 8, true); return g; }
template <class F> static void walk(const Grid& g, F f) { size_t i = 0; for (int right = kQrSide - 1; right >= 1; right -= 2) { if (right == 6) right = 5; for (int v = 0; v < kQrSide; ++v) for (int j = 0; j < 2; ++j) { int x = right - j; bool up = ((right + 1) & 2) == 0; int y = up ? kQrSide - 1 - v : v; if (!g.fixed[size_t(y * kQrSide + x)]) f(x, y, i++); } } }
std::vector<bool> qr_code(const std::string& t) {
  if (t.empty() || t.size() > 106) return {}; std::vector<uint8_t> d; int fill = 0; auto put = [&](int v, int n) { for (int i = n - 1; i >= 0; --i) { if (fill % 8 == 0) d.push_back(0); d.back() |= uint8_t((v >> i & 1) << (7 - fill % 8)); ++fill; } };
  put(4, 4); put(int(t.size()), 8); for (unsigned char c : t) put(c, 8); put(0, std::min(4, kData * 8 - fill)); while (fill % 8) put(0, 1); for (int p = 0xEC; int(d.size()) < kData; p ^= 0xEC ^ 0x11) { d.push_back(uint8_t(p)); fill += 8; }
  for (auto x : correction(d)) d.push_back(x); auto g = frame(); walk(g, [&](int x, int y, size_t i) { bool b = i < d.size() * 8 && (d[i >> 3] >> (7 - (i & 7)) & 1); g.on[size_t(y * kQrSide + x)] = b != ((x + y) % 2 == 0); }); return g.on;
}
std::string qr_read(const std::vector<bool>& q) {
  if (q.size() != size_t(kQrSide * kQrSide)) return {}; auto g = frame(); std::vector<uint8_t> d(kData + kEcc); walk(g, [&](int x, int y, size_t i) { if (i < d.size() * 8 && q[size_t(y * kQrSide + x)] != ((x + y) % 2 == 0)) d[i >> 3] |= uint8_t(1 << (7 - (i & 7))); });
  auto e = correction({d.begin(), d.begin() + kData}); for (int i = 0; i < kEcc; ++i) if (e[size_t(i)] != d[size_t(kData + i)]) return {}; if (d[0] >> 4 != 4) return {}; int n = (d[0] & 15) << 4 | d[1] >> 4; std::string r; for (int i = 0; i < n; ++i) r += char((d[size_t(1 + i)] & 15) << 4 | d[size_t(2 + i)] >> 4); return r;
}
