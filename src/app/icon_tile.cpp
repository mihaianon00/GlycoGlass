// SPDX-License-Identifier: GPL-3.0-only
#include "app/icon_tile.h"
#include <wincodec.h>
#include <winrt/base.h>
#include <algorithm>
#include <cmath>
#include <map>
const char* const kTilePath = "M42.04 0L77.96 0C89.93 0 95.98 0 102.63 2.06C109.75 4.65 115.35 10.25 117.94 17.37C120 23.88 120 29.93 120 42.04L120 77.96C120 89.93 120 95.98 117.94 102.63C115.35 109.75 109.75 115.35 102.63 117.94C95.98 120 89.93 120 77.96 120L42.04 120C29.93 120 23.88 120 17.37 117.94C10.25 115.35 4.65 109.75 2.06 102.63C0 95.98 0 89.93 0 77.96L0 42.04C0 29.93 0 23.88 2.06 17.37C4.65 10.25 10.25 4.65 17.37 2.06C23.88 0 29.93 0 42.04 0Z";
static int lum(uint32_t p) { return int((p >> 16 & 255) * 54 + (p >> 8 & 255) * 183 + (p & 255) * 19) >> 8; }
static uint32_t solid(uint32_t p) { uint32_t a = p >> 24; if (!a) return 0; auto k = [&](int s) { return std::min(255u, (p >> s & 255) * 255 / a) << s; }; return 0xFF000000 | k(16) | k(8) | k(0); }
IconLook study_icon(const Picture& p) {
  IconLook r; int x0 = p.w, y0 = p.h, x1 = -1, y1 = -1; int64_t n = 0, light = 0; for (int y = 0; y < p.h; ++y) for (int x = 0; x < p.w; ++x) { uint32_t q = p.px[size_t(y) * p.w + x]; if (q >> 24 < 60) continue; x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); if (q >> 24 > 200) { ++n; light += lum(solid(q)); } }
  if (x1 < x0 || !n) return r; r.box = {x0, y0, x1 - x0 + 1, y1 - y0 + 1}; r.bright = int(light / n); r.light = r.bright > 205; float cx = (x0 + x1) / 2.f, cy = (y0 + y1) / 2.f, full = float(n) / (float(r.box.w) * r.box.h);
  std::vector<uint32_t> edge; for (int i = 0; i < 72; ++i) {  // mergem din centru spre margine și luăm culoarea chiar de lângă ea
    float a = i * 6.2831853f / 72, c = std::cos(a), s = std::sin(a), last = -1; for (float d = 0; d < p.w + p.h; d += 1) { int x = int(cx + c * d + .5f), y = int(cy + s * d + .5f); if (x < 0 || y < 0 || x >= p.w || y >= p.h) break; if (p.px[size_t(y) * p.w + x] >> 24 > 200) last = d; } float d = last - std::max(2.f, r.box.w * .05f); if (d < r.box.w * .3f) continue; auto q = p.px[size_t(cy + s * d + .5f) * p.w + size_t(cx + c * d + .5f)]; if (q >> 24 > 230) edge.push_back(solid(q)); }
  if (edge.size() < 62 || full < .74f) return r; int64_t m[3]{}; for (auto q : edge) for (int k = 0; k < 3; ++k) m[k] += q >> k * 8 & 255; for (auto& v : m) v /= int64_t(edge.size()); int far_ = 0; for (auto q : edge) { int d = 0; for (int k = 0; k < 3; ++k) d = std::max(d, std::abs(int(q >> k * 8 & 255) - int(m[k]))); far_ += d > 46; }
  r.ground = 0xFF000000 | uint32_t(m[2]) << 16 | uint32_t(m[1]) << 8 | uint32_t(m[0]); if (far_ <= int(edge.size()) / 7) r.kind = IconLook::Solid; else if (full > .93f) r.kind = IconLook::Full; return r;
}
static uint32_t shade(uint32_t c, float k) { auto f = [&](int s) { float v = float(c >> s & 255); return uint32_t(std::clamp(k > 0 ? v + (255 - v) * k : v * (1 + k), 0.f, 255.f)) << s; }; return 0xFF000000 | f(16) | f(8) | f(0); }
static uint32_t rgba(uint32_t argb) { return argb << 8 | argb >> 24; }
Picture tile_icon(const Picture& p, int px, bool plain) {
  if (p.empty() || px < 8) return p; auto l = study_icon(p); if (l.box.w < 4 || l.box.h < 4) return p; float s = px / 120.f; uint32_t top, low; if (l.kind == IconLook::Free) { top = l.light ? 0xFF434C5A : 0xFFFFFFFF; low = l.light ? 0xFF12161D : 0xFFDFE7EF; } else { top = shade(l.ground, .10f); low = shade(l.ground, -.10f); } if (plain) top = low = l.kind == IconLook::Free ? l.light ? 0xFF2B3340 : 0xFFF4F7FA : l.ground;
  Canvas c(px, px, s, L"Segoe UI"); const std::pair<float, uint32_t> st[] = {{0.f, rgba(top)}, {1.f, rgba(low)}}; c.vertical({0, 0, 120, 120}, st);
  float side = float(std::max(l.box.w, l.box.h)), to = l.kind == IconLook::Free ? 88.f : l.kind == IconLook::Solid ? 122.f : 124.f, k = to / side; RectF at{60 - (l.box.x + l.box.w / 2.f) * k, 60 - (l.box.y + l.box.h / 2.f) * k, p.w * k, p.h * k}; c.picture(p.px.data(), p.w, p.h, at);
  const std::pair<float, uint32_t> hi[] = {{0.f, 0xFFFFFF2E}, {.46f, 0xFFFFFF05}, {.47f, 0xFFFFFF00}, {.82f, 0x00000000}, {1.f, 0x00000024}}; if (!plain) c.vertical({0, 0, 120, 120}, hi); auto v = c.pixels();
  Canvas m(px, px, s, L"Segoe UI"); m.shape(kTilePath, 0xFFFFFFFF); auto q = m.pixels(); Canvas e(px, px, s, L"Segoe UI"); e.push({.7f, .7f}, .9883f); e.shape(kTilePath, 0, 0xFFFFFFFF, 1.5f); e.pop(); auto w = e.pixels();
  for (int y = 0; y < px; ++y) { float t = float(y) / px, rim = t < .24f ? .85f - t * 2.4f : t < .72f ? .20f : .20f + (t - .72f) * .6f; for (int x = 0; x < px; ++x) { size_t i = size_t(y) * px + x; float a = (q[i] >> 24) / 255.f, h = plain ? 0 : (w[i] >> 24) / 255.f * rim; uint32_t o = uint32_t(a * 255 + .5f) << 24; for (int b = 0; b < 3; ++b) { float z = float(v[i] >> b * 8 & 255); z += (255 - z) * h; o |= uint32_t(std::min(255.f, z * a + .5f)) << b * 8; } v[i] = o; } } return {px, px, std::move(v)};
}
const Picture& own_icon(const std::string& name) {
  static std::map<std::string, Picture> all; auto [i, fresh] = all.try_emplace(name); if (!fresh) return i->second; std::wstring id = L"ICN_"; for (char c : name) id += wchar_t(toupper(c)); auto h = GetModuleHandleW(nullptr); HRSRC r = FindResourceW(h, id.c_str(), RT_RCDATA); if (!r) return i->second; auto* d = static_cast<BYTE*>(LockResource(LoadResource(h, r))); DWORD n = SizeofResource(h, r);
  using winrt::com_ptr; (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); com_ptr<IWICImagingFactory> f; com_ptr<IWICStream> s; com_ptr<IWICBitmapDecoder> c; com_ptr<IWICBitmapFrameDecode> fr; com_ptr<IWICFormatConverter> cv; UINT w = 0, hh = 0;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(f.put()))) || FAILED(f->CreateStream(s.put())) || FAILED(s->InitializeFromMemory(d, n)) || FAILED(f->CreateDecoderFromStream(s.get(), nullptr, WICDecodeMetadataCacheOnDemand, c.put())) || FAILED(c->GetFrame(0, fr.put())) || FAILED(f->CreateFormatConverter(cv.put())) || FAILED(cv->Initialize(fr.get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) || FAILED(cv->GetSize(&w, &hh)) || !w || !hh) return i->second;
  Picture p{int(w), int(hh), std::vector<uint32_t>(size_t(w) * hh)}; if (SUCCEEDED(cv->CopyPixels(nullptr, w * 4, UINT(p.px.size() * 4), reinterpret_cast<BYTE*>(p.px.data())))) i->second = std::move(p); return i->second;
}
std::string tinted(const std::string& n, const std::string& t) { return t == "craciun" ? n + "_rosu" : t == "flori" ? n + "_roz" : t == "jungla" ? n + "_verde" : t == "cockpit" || t == "holo" || t == "jucatori" ? n + "_neon" : n; }
void draw_icon(Canvas& c, const Picture& p, RectF r, float o) { if (!p.empty()) c.picture(p.px.data(), p.w, p.h, r, o); }
