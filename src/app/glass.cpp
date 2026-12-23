// SPDX-License-Identifier: GPL-3.0-only
#include "ui/palette.h"
#include "app/glass.h"
#include "app/ring_view.h"
#include "ui/layered.h"
#include <windows.h>
#include <shobjidl.h>
#include <wincodec.h>
#include <winrt/base.h>
#include <algorithm>
#include <cmath>
using winrt::com_ptr;
GlassStyle glass_style(const std::string& k, float r, float s) {
  if (k == "mat") return {r * s, 15 * s, 29 * s, 13 * s, .45f, 1};
  if (k == "contrast") return {r * s, 15 * s, 12 * s, 13 * s, .90f, 1, 0x070D16};
  return {r * s, 15 * s, 29 * s, 4.5f * s, .20f};
}
static int luma(uint32_t p) { return int((p >> 16 & 255) * 54 + (p >> 8 & 255) * 183 + (p & 255) * 19) >> 8; }
GlassStyle themed(GlassStyle s, const Theme& t) { if (t.tint > 0) { s.color = toned_rgb(t.glass); s.tint = std::max(s.tint, t.tint); } if (t.neon) s.strength = 0; return s; }
GlassStyle readable(GlassStyle s, std::span<const uint32_t> bg, float light) {
  if (bg.empty()) return s; bool bright = luma(s.color) > 150; int count[256]{}, n = 0; for (size_t i = 0; i < bg.size(); i += 7, ++n) ++count[luma(bg[i])];
  if (bright) { int y = 0, left = n / 10; while (y < 255 && (left -= count[y]) >= 0) ++y; float lit = float(luma(s.color)); if (y * (1 - s.tint) + lit * s.tint < light) s.tint = (light - y) / std::max(1.f, lit - y); s.tint = std::clamp(s.tint, 0.f, .97f); return s; }
  int y = 255, left = n / 10; while (y > 0 && (left -= count[y]) >= 0) --y;  // cât de luminoase sunt zonele deschise (sar peste 10% din puncte, de exemplu stele)
  float dark = float(luma(s.color)); if (y * (1 - s.tint) + dark * s.tint > light) s.tint = (y - light) / (y - dark); return s;
}
static void blur(std::vector<uint32_t>& v, int w, int h, int r) {  // trei treceri de medie = aproape Gauss
  if (r < 1) return; std::vector<uint32_t> t(v.size()); const int n = 2 * r + 1; const uint32_t k = 65536 / n;
  std::vector<uint32_t> sb(w), sg(w), sr(w);
  for (int pass = 0; pass < 3; ++pass) {
    for (int y = 0; y < h; ++y) { const uint32_t* s = &v[size_t(y) * w]; uint32_t* d = &t[size_t(y) * w]; uint32_t b = 0, g = 0, R = 0; auto at = [&](int x) { return s[std::clamp(x, 0, w - 1)]; };
      for (int x = -r; x <= r; ++x) { auto p = at(x); b += p & 255; g += p >> 8 & 255; R += p >> 16 & 255; }
      for (int x = 0; x < w; ++x) { d[x] = (b * k + 32768) >> 16 | ((g * k + 32768) >> 16) << 8 | ((R * k + 32768) >> 16) << 16; auto a = at(x + r + 1), o = at(x - r); b += (a & 255) - (o & 255); g += (a >> 8 & 255) - (o >> 8 & 255); R += (a >> 16 & 255) - (o >> 16 & 255); } }
    std::fill(sb.begin(), sb.end(), 0); std::fill(sg.begin(), sg.end(), 0); std::fill(sr.begin(), sr.end(), 0); auto row = [&](int y) { return &t[size_t(std::clamp(y, 0, h - 1)) * w]; };
    for (int y = -r; y <= r; ++y) { auto* p = row(y); for (int x = 0; x < w; ++x) { sb[x] += p[x] & 255; sg[x] += p[x] >> 8 & 255; sr[x] += p[x] >> 16 & 255; } }
    for (int y = 0; y < h; ++y) { uint32_t* d = &v[size_t(y) * w]; auto *a = row(y + r + 1), *o = row(y - r); for (int x = 0; x < w; ++x) { d[x] = (sb[x] * k + 32768) >> 16 | ((sg[x] * k + 32768) >> 16) << 8 | ((sr[x] * k + 32768) >> 16) << 16; sb[x] += (a[x] & 255) - (o[x] & 255); sg[x] += (a[x] >> 8 & 255) - (o[x] >> 8 & 255); sr[x] += (a[x] >> 16 & 255) - (o[x] >> 16 & 255); } }
  }
}
// Lentila: marginea îndoaie imaginea, cu o ușoară separare a culorilor. Aceeași formulă ca în machetele noastre.
Glass::Glass(std::vector<uint32_t> bg, int w, int h, const GlassStyle& s) : bg_(std::move(bg)), soft_(bg_), w_(w), h_(h), s_(s) {
  blur(soft_, w, h, int(std::lround(s.blur * .58f))); const float T[3] = {float(s.color & 255), float(s.color >> 8 & 255), float(s.color >> 16 & 255)};  // B, G, R
  for (int k = 0; k < 3; ++k) for (int v = 0; v < 256; ++v) lut_[k][v] = uint32_t(v * (1 - s.tint) + T[k] * s.tint + .5f);
}
void Glass::draw(std::vector<uint32_t>& out, int ow, int ox, int oy, int fx, int fy, int w, int h, float radius) const {
  if (w < 1 || h < 1) return; const auto& s = s_; const int oh = int(out.size() / ow); const float r = std::min({radius, w / 2.f, h / 2.f}), A = s.tint, thin = std::max(1.2f, s.edge * .08f); const float T[3] = {float(s.color & 255), float(s.color >> 8 & 255), float(s.color >> 16 & 255)};
  for (int j = std::max(0, -oy); j < h && j + oy < oh; ++j) { const int row = std::clamp(j + fy, 0, h_ - 1); for (int i = std::max(0, -ox); i < w && i + ox < ow; ++i) {
    size_t p = size_t(j + oy) * ow + i + ox; float cx = i - w / 2.f + .5f, cy = j - h / 2.f + .5f, qx = std::fabs(cx) - (w / 2.f - r), qy = std::fabs(cy) - (h / 2.f - r), nx, ny, sd;
    if (qx > 0 && qy > 0) { float l = std::sqrt(qx * qx + qy * qy); sd = l - r; nx = qx / l; ny = qy / l; } else if (qx > qy) { sd = qx - r; nx = 1; ny = 0; } else { sd = qy - r; nx = 0; ny = 1; }
    if (sd > 0) continue; float e = -sd;
    if (e >= s.edge) { auto q = soft_[size_t(row) * w_ + std::clamp(i + fx, 0, w_ - 1)]; out[p] = 0xFF000000 | lut_[2][q >> 16 & 255] << 16 | lut_[1][q >> 8 & 255] << 8 | lut_[0][q & 255]; continue; }
    if (cx < 0) nx = -nx; if (cy < 0) ny = -ny;
    float b = 1 - e / s.edge, m = b * b * s.strength, mix = std::max(e / s.edge, s.haze), li = std::max(0.f, -nx * .55f - ny * .83f), lo = std::max(0.f, nx * .55f + ny * .83f), rim = e < thin ? .62f * li + .34f * lo + .12f : b * b * b * (.20f * li + .10f * lo), al = std::min(1.f, e); uint32_t o = uint32_t(al * 255 + .5f) << 24;
    for (int k = 0; k < 3; ++k) {  // k: 0 albastru, 1 verde, 2 roșu
      float mm = m * (1 + (1 - k) * .16f); int sx = std::clamp(int(i - nx * mm) + fx, 0, w_ - 1), sy = std::clamp(int(j - ny * mm) + fy, 0, h_ - 1); size_t q = size_t(sy) * w_ + sx; int sh = k * 8;
      float v = float(bg_[q] >> sh & 255) * (1 - mix) + float(soft_[q] >> sh & 255) * mix; v = v * (1 - A) + T[k] * A; v += (255 - v) * rim; o |= uint32_t(std::min(255.f, v) * al) << sh;
    }
    out[p] = o;
  } }
}
std::vector<uint32_t> make_glass(std::span<const uint32_t> bg, int w, int h, const GlassStyle& s) { std::vector<uint32_t> out(size_t(w) * h); Glass({bg.begin(), bg.end()}, w, h, s).draw(out, w, 0, 0, 0, 0, w, h, s.radius); return out; }
RectF wallpaper_source(RectF a, float mw, float mh, float iw, float ih, Fit f) {
  if (f == Fit::Stretch) return {a.x * iw / mw, a.y * ih / mh, a.w * iw / mw, a.h * ih / mh};
  float k = f == Fit::Center ? 1 : f == Fit::Fill ? std::max(mw / iw, mh / ih) : std::min(mw / iw, mh / ih);
  return {(a.x - (mw - iw * k) / 2) / k, (a.y - (mh - ih * k) / 2) / k, a.w / k, a.h / k};
}
static std::wstring pretend_; void pretend_wallpaper(const std::wstring& f) { pretend_ = f; }
std::vector<uint32_t> wallpaper_crop(RectI r) { return wallpaper_view(r, r.w, r.h); }
std::vector<uint32_t> wallpaper_view(RectI r, int ow, int oh) {
  (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); std::vector<uint32_t> out(size_t(ow) * oh, 0xFF0E1E30);
  com_ptr<IDesktopWallpaper> dw; if (FAILED(CoCreateInstance(CLSID_DesktopWallpaper, nullptr, CLSCTX_ALL, IID_PPV_ARGS(dw.put())))) return out;
  COLORREF col = 0; if (SUCCEEDED(dw->GetBackgroundColor(&col))) std::fill(out.begin(), out.end(), 0xFF000000 | GetRValue(col) << 16 | GetGValue(col) << 8 | GetBValue(col));
  POINT c{r.x + r.w / 2, r.y + r.h / 2}; MONITORINFO mi{sizeof mi}; GetMonitorInfoW(MonitorFromPoint(c, MONITOR_DEFAULTTONEAREST), &mi); std::wstring path = pretend_; UINT n = 0; dw->GetMonitorDevicePathCount(&n);
  for (UINT i = 0; i < n && path.empty(); ++i) { LPWSTR id = nullptr, f = nullptr; RECT q{}; if (FAILED(dw->GetMonitorDevicePathAt(i, &id))) continue; if (SUCCEEDED(dw->GetMonitorRECT(id, &q)) && EqualRect(&q, &mi.rcMonitor) && SUCCEEDED(dw->GetWallpaper(id, &f)) && f) path = f; CoTaskMemFree(f); CoTaskMemFree(id); }
  if (path.empty()) { LPWSTR f = nullptr; if (SUCCEEDED(dw->GetWallpaper(nullptr, &f)) && f) path = f; CoTaskMemFree(f); } if (path.empty()) return out;
  DESKTOP_WALLPAPER_POSITION pos = DWPOS_FILL; dw->GetPosition(&pos);
  com_ptr<IWICImagingFactory> wic; com_ptr<IWICBitmapDecoder> d; com_ptr<IWICBitmapFrameDecode> fr; UINT iw = 0, ih = 0;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(wic.put()))) || FAILED(wic->CreateDecoderFromFilename(path.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, d.put())) || FAILED(d->GetFrame(0, fr.put())) || FAILED(fr->GetSize(&iw, &ih)) || !iw || !ih) return out;
  auto mon = monitor_at(c); RECT M{mon.x, mon.y, mon.x + mon.w, mon.y + mon.h}; float mw = float(M.right - M.left), mh = float(M.bottom - M.top); auto fit = pos == DWPOS_STRETCH ? Fit::Stretch : pos == DWPOS_FIT ? Fit::Fit : pos == DWPOS_CENTER || pos == DWPOS_TILE ? Fit::Center : Fit::Fill;
  auto s = wallpaper_source({float(r.x - M.left), float(r.y - M.top), float(r.w), float(r.h)}, mw, mh, float(iw), float(ih), fit);
  float x0 = std::max(0.f, s.x), y0 = std::max(0.f, s.y), x1 = std::min(float(iw), s.x + s.w), y1 = std::min(float(ih), s.y + s.h); if (x1 - x0 < 1 || y1 - y0 < 1) return out;
  float kx = ow / s.w, ky = oh / s.h; int ox = int((x0 - s.x) * kx), oy = int((y0 - s.y) * ky), dwid = std::clamp(int(std::lround((x1 - x0) * kx)), 1, std::max(1, ow - ox)), dh = std::clamp(int(std::lround((y1 - y0) * ky)), 1, std::max(1, oh - oy));
  com_ptr<IWICFormatConverter> cv; com_ptr<IWICBitmapClipper> cl; com_ptr<IWICBitmapScaler> sc; WICRect wr{int(x0), int(y0), std::max(1, int(x1) - int(x0)), std::max(1, int(y1) - int(y0))};
  if (FAILED(wic->CreateFormatConverter(cv.put())) || FAILED(wic->CreateBitmapClipper(cl.put())) || FAILED(wic->CreateBitmapScaler(sc.put())) || FAILED(cl->Initialize(fr.get(), &wr)) || FAILED(cv->Initialize(cl.get(), GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) || FAILED(sc->Initialize(cv.get(), dwid, dh, WICBitmapInterpolationModeFant))) return out;
  std::vector<uint32_t> px(size_t(dwid) * dh); if (FAILED(sc->CopyPixels(nullptr, dwid * 4, UINT(px.size() * 4), reinterpret_cast<BYTE*>(px.data())))) return out;
  for (int y = 0; y < dh; ++y) for (int x = 0; x < dwid; ++x) out[size_t(y + oy) * ow + x + ox] = px[size_t(y) * dwid + x] | 0xFF000000;
  return out;
}
void soften(std::vector<uint32_t>& v, int w, int h, int r) { blur(v, w, h, r); for (auto& p : v) p |= 0xFF000000; }
std::vector<uint32_t> panel_glass(RectI r, float rad, const Theme& t, float s) { auto st = glass_style("mat", t.neon ? 1 : rad, s); st.tint = .80f; st.color = t.tint > 0 ? t.glass : 0x081220; if (t.bright) st.tint = .90f; if (!t.neon) return make_glass(wallpaper_crop(r), r.w, r.h, st); st.strength = 0; st.tint = .88f; auto v = make_glass(wallpaper_crop(r), r.w, r.h, st); cut_corners(v, r.w, {0, 0, r.w, r.h}, int(kCut * s)); Canvas c(r.w, r.h, s, t.font, v.data()); draw_frame(c, {0, 0, c.w(), c.h()}, t); return c.pixels(); }
