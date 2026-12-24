// SPDX-License-Identifier: GPL-3.0-only
#include "ui/canvas.h"
#include "core/safely.h"
#include "ui/palette.h"
#include <windows.h>
#include <d2d1_1.h>
#include <d2d1helper.h>
#include <dwrite_2.h>
#include <wincodec.h>
#include <winrt/base.h>
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>
#include <numbers>
using winrt::com_ptr; using winrt::check_hresult;
struct Fact {
  com_ptr<ID2D1Factory> d2d; com_ptr<IDWriteFactory> dw; com_ptr<IWICImagingFactory> wic; com_ptr<ID2D1StrokeStyle> round, dash;
  Fact() {
    (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    check_hresult(D2D1CreateFactory(D2D1_FACTORY_TYPE_MULTI_THREADED, d2d.put()));
    check_hresult(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), reinterpret_cast<IUnknown**>(dw.put())));
    check_hresult(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(wic.put())));
    auto rs = D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND); check_hresult(d2d->CreateStrokeStyle(rs, nullptr, 0, round.put()));
    auto ds = D2D1::StrokeStyleProperties(); ds.dashStyle = D2D1_DASH_STYLE_CUSTOM; float d[] = {3, 3}; check_hresult(d2d->CreateStrokeStyle(ds, d, 2, dash.put()));
  }
};
// O singură fabrică pentru toate desenele. Direct2D și DirectWrite strâng în ea memorie; după o animație o lăsăm să plece și se face alta la următorul desen.
static std::mutex guard; static std::shared_ptr<Fact> shared; static ULONGLONG used = 0; int canvas_idle() { std::lock_guard k(guard); return shared ? int(std::min<ULONGLONG>(GetTickCount64() - used, 1'000'000)) : -1; }
static std::shared_ptr<Fact> fact() { std::lock_guard k(guard); used = GetTickCount64(); if (!shared) shared = std::make_shared<Fact>(); return shared; }
void rest_canvas() { std::shared_ptr<Fact> old; { std::lock_guard k(guard); old.swap(shared); } }
static bool has_font(const std::wstring& n) { LOGFONTW q{}; q.lfCharSet = DEFAULT_CHARSET; wcsncpy_s(q.lfFaceName, n.c_str(), _TRUNCATE); bool yes = false; HDC d = GetDC(nullptr); EnumFontFamiliesExW(d, &q, [](const LOGFONTW*, const TEXTMETRICW*, DWORD, LPARAM p) -> int { *reinterpret_cast<bool*>(p) = true; return 0; }, LPARAM(&yes), 0); ReleaseDC(nullptr, d); return yes; }
const wchar_t* font_here(const std::wstring& n) {
  static std::mutex lock; static std::map<std::wstring, std::wstring> known; std::lock_guard k(lock); if (auto i = known.find(n); i != known.end()) return i->second.c_str(); static const bool old = GetEnvironmentVariableW(L"DL_WIN10", nullptr, 0) > 0;  // DL_WIN10: numai pentru probe
  bool fresh = n.starts_with(L"Segoe UI Variable") || n == L"Segoe Fluent Icons" || n.starts_with(L"Cascadia"); auto use = n; if ((old && fresh) || !has_font(n)) use = n == L"Segoe Fluent Icons" ? L"Segoe MDL2 Assets" : n.starts_with(L"Cascadia") ? L"Consolas" : L"Segoe UI"; return known.emplace(n, use).first->second.c_str();
}
// Scrisul nostru: „Text” la mărimi mici, unde literele au loc între ele, „Display” la titluri și cifre; grosimea coboară o treaptă, ca scrisul să fie fin și clar
static bool ours(std::wstring_view n) { return n == L"GlycoGlass"; }
static const wchar_t* cut_for(const std::wstring& n, float size) { return font_here(!ours(n) ? n : size < 11.5f ? L"Segoe UI Variable Small" : size < 21 ? L"Segoe UI Variable Text" : L"Segoe UI Variable Display"); }
static int fine_weight(std::wstring_view n, const TextStyle& t) { if (!ours(n)) return t.weight; return t.weight >= 780 ? 700 : t.weight >= 640 ? 600 : t.weight >= 580 ? 500 : t.weight >= 500 ? 400 : t.weight; }
struct Canvas::Impl {
  std::shared_ptr<Fact> f_ = fact(); int w, h; float s; std::wstring font; com_ptr<IWICBitmap> bmp; com_ptr<ID2D1RenderTarget> rt; com_ptr<ID2D1SolidColorBrush> br; bool open = true; std::vector<D2D1_MATRIX_3X2_F> places;
  ID2D1SolidColorBrush* b(uint32_t c) { c = toned(c); br->SetColor(D2D1::ColorF((c >> 24) / 255.f, (c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f)); return br.get(); }
  com_ptr<IDWriteTextLayout> layout(const std::wstring& t, const TextStyle& st, float mw, float mh) {
    com_ptr<IDWriteTextFormat> f; check_hresult(f_->dw->CreateTextFormat(cut_for(st.font ? std::wstring(st.font) : font, st.size), nullptr, DWRITE_FONT_WEIGHT(fine_weight(st.font ? std::wstring_view(st.font) : std::wstring_view(font), st)), DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, st.size, L"ro-RO", f.put()));
    f->SetWordWrapping(st.wrap ? DWRITE_WORD_WRAPPING_WRAP : DWRITE_WORD_WRAPPING_NO_WRAP);
    f->SetTextAlignment(st.h == Align::Left ? DWRITE_TEXT_ALIGNMENT_LEADING : st.h == Align::Right ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_CENTER);
    f->SetParagraphAlignment(st.v == Align::Left ? DWRITE_PARAGRAPH_ALIGNMENT_NEAR : st.v == Align::Right ? DWRITE_PARAGRAPH_ALIGNMENT_FAR : DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    com_ptr<IDWriteInlineObject> dots; f_->dw->CreateEllipsisTrimmingSign(f.get(), dots.put()); DWRITE_TRIMMING tr{DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0}; f->SetTrimming(&tr, dots.get());
    com_ptr<IDWriteTextLayout> l; check_hresult(f_->dw->CreateTextLayout(t.c_str(), UINT32(t.size()), f.get(), mw, mh, l.put())); if (st.strike) l->SetStrikethrough(TRUE, {0, UINT32(t.size())}); return l;
  }
  void end() { if (open) { rt->EndDraw(); open = false; } }
};
Canvas::Canvas(int w, int h, float s, std::wstring font, const uint32_t* bg) : p_(new Impl{fact(), w, h, s, std::move(font)}) {
  auto& p = *p_; check_hresult(p_->f_->wic->CreateBitmap(w, h, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, p.bmp.put()));
  if (bg) { com_ptr<IWICBitmapLock> l; WICRect r{0, 0, w, h}; check_hresult(when_free([&] { return p.bmp->Lock(&r, WICBitmapLockWrite, l.put()); })); UINT st, n; BYTE* d; l->GetStride(&st); l->GetDataPointer(&n, &d); for (int y = 0; y < h; ++y) memcpy(d + size_t(st) * y, bg + size_t(w) * y, size_t(w) * 4); }
  auto pr = D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE, D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96 * s, 96 * s);
  check_hresult(p_->f_->d2d->CreateWicBitmapRenderTarget(p.bmp.get(), pr, p.rt.put())); check_hresult(p.rt->CreateSolidColorBrush(D2D1::ColorF(0), p.br.put()));
  p.rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE); p.rt->BeginDraw(); if (!bg) p.rt->Clear(D2D1::ColorF(0, 0.f));
}
Canvas::~Canvas() { p_->end(); }
float Canvas::w() const { return p_->w / p_->s; } float Canvas::h() const { return p_->h / p_->s; } float Canvas::scale() const { return p_->s; } int Canvas::pw() const { return p_->w; } int Canvas::ph() const { return p_->h; }
static D2D1_RECT_F R(RectF r) { return {r.x, r.y, r.x + r.w, r.y + r.h}; }
void Canvas::fill(RectF r, float rad, uint32_t c) { p_->rt->FillRoundedRectangle({R(r), rad, rad}, p_->b(c)); }
void Canvas::stroke(RectF r, float rad, uint32_t c, float w, bool d) { p_->rt->DrawRoundedRectangle({R(r), rad, rad}, p_->b(c), w, d ? p_->f_->dash.get() : nullptr); }
void Canvas::circle(Pt c, float r, uint32_t k) { p_->rt->FillEllipse({{c.x, c.y}, r, r}, p_->b(k)); }
void Canvas::ring(Pt c, float r, uint32_t k, float w) { p_->rt->DrawEllipse({{c.x, c.y}, r, r}, p_->b(k), w); }
void Canvas::line(Pt a, Pt b, uint32_t c, float w, bool d) { p_->rt->DrawLine({a.x, a.y}, {b.x, b.y}, p_->b(c), w, d ? p_->f_->dash.get() : p_->f_->round.get()); }
void Canvas::path(std::span<const Pt> v, uint32_t c, float w) {
  if (v.size() < 2) return; com_ptr<ID2D1PathGeometry> g; com_ptr<ID2D1GeometrySink> s; check_hresult(p_->f_->d2d->CreatePathGeometry(g.put())); check_hresult(g->Open(s.put()));
  s->BeginFigure({v[0].x, v[0].y}, D2D1_FIGURE_BEGIN_HOLLOW); for (auto& q : v.subspan(1)) s->AddLine({q.x, q.y}); s->EndFigure(D2D1_FIGURE_END_OPEN); s->Close(); p_->rt->DrawGeometry(g.get(), p_->b(c), w, p_->f_->round.get());
}
void Canvas::image(Canvas& o, Pt at) { o.p_->end(); com_ptr<ID2D1Bitmap> b; if (SUCCEEDED(p_->rt->CreateBitmapFromWicBitmap(o.p_->bmp.get(), b.put()))) p_->rt->DrawBitmap(b.get(), D2D1::RectF(at.x, at.y, at.x + o.w(), at.y + o.h()), 1, D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR); }
void Canvas::picture(const uint32_t* px, int w, int h, RectF r, float op, float rad) {
  if (!px || w < 1 || h < 1 || r.w <= 0 || r.h <= 0) return; com_ptr<ID2D1Bitmap> b; if (FAILED(p_->rt->CreateBitmap({UINT32(w), UINT32(h)}, px, UINT32(w) * 4, D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)), b.put()))) return;
  if (rad <= 0) { p_->rt->DrawBitmap(b.get(), R(r), op, D2D1_BITMAP_INTERPOLATION_MODE_LINEAR); return; }
  com_ptr<ID2D1BitmapBrush> k; if (FAILED(p_->rt->CreateBitmapBrush(b.get(), k.put()))) return; k->SetTransform(D2D1::Matrix3x2F::Scale(r.w / w, r.h / h) * D2D1::Matrix3x2F::Translation(r.x, r.y)); k->SetOpacity(op); p_->rt->FillRoundedRectangle({R(r), rad, rad}, k.get());
}
void Canvas::arc(Pt c, float r, float from, float part, uint32_t col, float w) {
  part = std::min(part, 1.f); if (part <= 0) return; if (part > .999f) { ring(c, r, col, w); return; } auto q = [&](float t) { float a = (t - .25f) * 6.2831853f; return D2D1::Point2F(c.x + r * std::cos(a), c.y + r * std::sin(a)); };
  com_ptr<ID2D1PathGeometry> g; com_ptr<ID2D1GeometrySink> s; check_hresult(p_->f_->d2d->CreatePathGeometry(g.put())); check_hresult(g->Open(s.put())); s->BeginFigure(q(from), D2D1_FIGURE_BEGIN_HOLLOW); s->AddArc({q(from + part), {r, r}, 0, D2D1_SWEEP_DIRECTION_CLOCKWISE, part > .5f ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL}); s->EndFigure(D2D1_FIGURE_END_OPEN); s->Close(); p_->rt->DrawGeometry(g.get(), p_->b(col), w, p_->f_->round.get());
}
void Canvas::glyph(wchar_t g, RectF r, float size, uint32_t c) { TextStyle t{size, c, 400, Align::Center}; t.font = L"Segoe Fluent Icons"; text(std::wstring(1, g), r, t); }
void Canvas::clip(RectF r) { p_->rt->PushAxisAlignedClip(R(r), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE); } void Canvas::unclip() { p_->rt->PopAxisAlignedClip(); }
static D2D1_COLOR_F K(uint32_t c) { c = toned(c); return D2D1::ColorF((c >> 24) / 255.f, (c >> 16 & 255) / 255.f, (c >> 8 & 255) / 255.f, (c & 255) / 255.f); }
static com_ptr<ID2D1PathGeometry> geometry(ID2D1Factory* f, std::string_view d) {
  com_ptr<ID2D1PathGeometry> g; com_ptr<ID2D1GeometrySink> s; check_hresult(f->CreatePathGeometry(g.put())); check_hresult(g->Open(s.put())); s->SetFillMode(D2D1_FILL_MODE_WINDING);
  const char *p = d.data(), *e = p + d.size(); char k = 0; bool open = false; D2D1_POINT_2F at{}, start{}, ctl{}; bool had_q = false;
  auto skip = [&] { while (p < e && (*p == ' ' || *p == ',' || *p == '\n')) ++p; }; auto num = [&] { skip(); float v = 0; auto r = std::from_chars(p, e, v); p = r.ec == std::errc() ? r.ptr : e; return v; }; auto pt = [&](bool rel) { float x = num(), y = num(); return rel ? D2D1::Point2F(at.x + x, at.y + y) : D2D1::Point2F(x, y); };
  auto close = [&](bool z) { if (open) s->EndFigure(z ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN); open = false; }; auto begin = [&] { if (!open) { s->BeginFigure(at, D2D1_FIGURE_BEGIN_FILLED); start = at; open = true; } };
  for (skip(); p < e; skip()) {
    if ((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z')) k = *p++; bool rel = k >= 'a'; char u = rel ? char(k - 32) : k; bool q = false;
    if (u == 'Z') { close(true); at = start; k = 0; continue; } if (u == 'M') { auto n = pt(rel); close(false); at = n; k = rel ? 'l' : 'L'; begin(); continue; } if (!u) break; begin();
    if (u == 'L') { at = pt(rel); s->AddLine(at); } else if (u == 'H') { at.x = num() + (rel ? at.x : 0); s->AddLine(at); } else if (u == 'V') { at.y = num() + (rel ? at.y : 0); s->AddLine(at); }
    else if (u == 'Q' || u == 'T') { ctl = u == 'Q' ? pt(rel) : had_q ? D2D1::Point2F(2 * at.x - ctl.x, 2 * at.y - ctl.y) : at; at = pt(rel); s->AddQuadraticBezier({ctl, at}); q = true; } else if (u == 'C') { auto a = pt(rel), b = pt(rel); at = pt(rel); s->AddBezier({a, b, at}); } else break;
    had_q = q;
  }
  close(false); if (FAILED(s->Close())) return nullptr; return g;
}
void Canvas::shape(std::string_view d, uint32_t fill, uint32_t stroke, float width) { auto g = geometry(p_->f_->d2d.get(), d); if (!g) return; if (fill & 255) p_->rt->FillGeometry(g.get(), p_->b(fill)); if (width > 0) p_->rt->DrawGeometry(g.get(), p_->b(stroke), width, p_->f_->round.get()); }
static com_ptr<ID2D1GradientStopCollection> stops_of(ID2D1RenderTarget* rt, Canvas::Stops v) { std::vector<D2D1_GRADIENT_STOP> g; for (auto& [at, c] : v) g.push_back({at, K(c)}); com_ptr<ID2D1GradientStopCollection> s; if (g.empty() || FAILED(rt->CreateGradientStopCollection(g.data(), UINT32(g.size()), s.put()))) return nullptr; return s; }
static com_ptr<ID2D1LinearGradientBrush> fade(ID2D1RenderTarget* rt, Canvas::Stops v, float y0, float y1) { com_ptr<ID2D1LinearGradientBrush> b; if (auto s = stops_of(rt, v)) rt->CreateLinearGradientBrush({{0, y0}, {0, y1}}, s.get(), b.put()); return b; }
void Canvas::shape(std::string_view d, Stops v, float y0, float y1) { auto g = geometry(p_->f_->d2d.get(), d); if (auto b = fade(p_->rt.get(), v, y0, y1); g && b) p_->rt->FillGeometry(g.get(), b.get()); }
void Canvas::rim(Pt c, float r, Stops v, float w) { if (auto b = fade(p_->rt.get(), v, c.y - r, c.y + r)) p_->rt->DrawEllipse({{c.x, c.y}, r, r}, b.get(), w); }
void Canvas::ball(Pt c, float r, Stops v, Pt l, float reach) { com_ptr<ID2D1RadialGradientBrush> b; float R = r * reach; if (auto s = stops_of(p_->rt.get(), v); s && SUCCEEDED(p_->rt->CreateRadialGradientBrush({{c.x + l.x * r, c.y + l.y * r}, {}, R, R}, s.get(), b.put()))) p_->rt->FillEllipse({{c.x, c.y}, r, r}, b.get()); }
void Canvas::ellipse(Pt c, float rx, float ry, uint32_t k) { p_->rt->FillEllipse({{c.x, c.y}, rx, ry}, p_->b(k)); }
void Canvas::vertical(RectF r, std::span<const std::pair<float, uint32_t>> v) {
  std::vector<D2D1_GRADIENT_STOP> g; for (auto& [at, c] : v) g.push_back({at, K(c)}); com_ptr<ID2D1GradientStopCollection> s; com_ptr<ID2D1LinearGradientBrush> b; if (FAILED(p_->rt->CreateGradientStopCollection(g.data(), UINT32(g.size()), s.put())) || FAILED(p_->rt->CreateLinearGradientBrush({{r.x, r.y}, {r.x, r.y + r.h}}, s.get(), b.put()))) return; p_->rt->FillRectangle(R(r), b.get());
}
void Canvas::glow(Pt c, float r, uint32_t k) {
  D2D1_GRADIENT_STOP g[] = {{0, K(k)}, {1, K(k & 0xFFFFFF00)}}; com_ptr<ID2D1GradientStopCollection> s; com_ptr<ID2D1RadialGradientBrush> b; if (FAILED(p_->rt->CreateGradientStopCollection(g, 2, s.put())) || FAILED(p_->rt->CreateRadialGradientBrush({{c.x, c.y}, {}, r, r}, s.get(), b.put()))) return; p_->rt->FillEllipse({{c.x, c.y}, r, r}, b.get());
}
void Canvas::push(Pt a, float k, float deg) { D2D1_MATRIX_3X2_F m; p_->rt->GetTransform(&m); p_->places.push_back(m); p_->rt->SetTransform(D2D1::Matrix3x2F::Scale(k, k) * D2D1::Matrix3x2F::Rotation(deg) * D2D1::Matrix3x2F::Translation(a.x, a.y) * *D2D1::Matrix3x2F::ReinterpretBaseType(&m)); }
void Canvas::pop() { if (p_->places.empty()) return; p_->rt->SetTransform(p_->places.back()); p_->places.pop_back(); }
void Canvas::text(const std::wstring& t, RectF r, const TextStyle& st) { if (t.empty() || r.w <= 0 || r.h <= 0) return; auto l = p_->layout(t, st, r.w, r.h); p_->rt->DrawTextLayout({r.x, r.y}, l.get(), p_->b(st.color)); }
float Canvas::measure(const std::wstring& t, const TextStyle& st, float mw, float* h) { auto l = p_->layout(t, st, mw, 10000); DWRITE_TEXT_METRICS m; l->GetMetrics(&m); if (h) *h = m.height; return m.widthIncludingTrailingWhitespace; }
void Canvas::read(void* dst, int stride) { p_->end(); check_hresult(when_free([&] { return p_->bmp->CopyPixels(nullptr, stride, UINT(stride) * p_->h, static_cast<BYTE*>(dst)); })); }
std::vector<uint32_t> Canvas::pixels() { std::vector<uint32_t> v(size_t(p_->w) * p_->h); read(v.data(), p_->w * 4); return v; }
bool save_png(const std::filesystem::path& f, std::span<const uint32_t> px, int w, int h) {
  com_ptr<IWICStream> s; com_ptr<IWICBitmapEncoder> e; com_ptr<IWICBitmapFrameEncode> fr; com_ptr<IWICBitmap> b, c; auto hold = fact(); auto& W = hold->wic;
  if (FAILED(W->CreateBitmapFromMemory(w, h, GUID_WICPixelFormat32bppPBGRA, w * 4, UINT(px.size_bytes()), reinterpret_cast<BYTE*>(const_cast<uint32_t*>(px.data())), b.put())) || FAILED(W->CreateStream(s.put())) || FAILED(s->InitializeFromFilename(f.c_str(), GENERIC_WRITE)) || FAILED(W->CreateEncoder(GUID_ContainerFormatPng, nullptr, e.put())) || FAILED(e->Initialize(s.get(), WICBitmapEncoderNoCache)) || FAILED(e->CreateNewFrame(fr.put(), nullptr)) || FAILED(fr->Initialize(nullptr)) || FAILED(fr->WriteSource(b.get(), nullptr))) return false;
  return SUCCEEDED(fr->Commit()) && SUCCEEDED(e->Commit());
}
bool save_jpg(const std::filesystem::path& f, std::span<const uint32_t> px, int w, int h, float quality) {
  com_ptr<IWICStream> s; com_ptr<IWICBitmapEncoder> e; com_ptr<IWICBitmapFrameEncode> fr; com_ptr<IWICBitmap> b; com_ptr<IPropertyBag2> bag; auto hold = fact(); auto& W = hold->wic; WICPixelFormatGUID pf = GUID_WICPixelFormat24bppBGR;
  if (FAILED(W->CreateBitmapFromMemory(w, h, GUID_WICPixelFormat32bppBGR, w * 4, UINT(px.size_bytes()), reinterpret_cast<BYTE*>(const_cast<uint32_t*>(px.data())), b.put())) || FAILED(W->CreateStream(s.put())) || FAILED(s->InitializeFromFilename(f.c_str(), GENERIC_WRITE)) || FAILED(W->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, e.put())) || FAILED(e->Initialize(s.get(), WICBitmapEncoderNoCache)) || FAILED(e->CreateNewFrame(fr.put(), bag.put()))) return false;
  wchar_t n[] = L"ImageQuality"; PROPBAG2 o{}; o.pstrName = n; VARIANT v; VariantInit(&v); v.vt = VT_R4; v.fltVal = quality; bag->Write(1, &o, &v);
  return SUCCEEDED(fr->Initialize(bag.get())) && SUCCEEDED(fr->SetSize(w, h)) && SUCCEEDED(fr->SetPixelFormat(&pf)) && SUCCEEDED(fr->WriteSource(b.get(), nullptr)) && SUCCEEDED(fr->Commit()) && SUCCEEDED(e->Commit());
}
void draw_arrow(Canvas& c, Pt p, float s, int t, uint32_t col) {
  if (t < 0 || t > 6) return; static const float deg[] = {-90, -90, -45, 0, 45, 90, 90}; double a = deg[t] * std::numbers::pi / 180; float cs = float(std::cos(a)), sn = float(std::sin(a)), w = s * .13f;
  auto one = [&](float off) {
    auto q = [&](float x, float y) { y += off; return Pt{p.x + (x * cs - y * sn) * s, p.y + (x * sn + y * cs) * s}; }; Pt head[] = {q(.12f, -.32f), q(.44f, 0), q(.12f, .32f)};
    c.line(q(-.44f, 0), q(.42f, 0), col, w); c.path(head, col, w);
  };
  if (t == 0 || t == 6) { one(-.36f); one(.36f); } else one(0);
}
