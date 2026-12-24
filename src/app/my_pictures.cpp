// SPDX-License-Identifier: GPL-3.0-only
#include "app/my_pictures.h"
#include "app/backdrop.h"
#include "core/strings_ro.h"
#include <propidl.h>
#include <wincodec.h>
#include <winrt/base.h>
#include <algorithm>
#include <cmath>
namespace fs = std::filesystem; using winrt::com_ptr;
static fs::path g_dir; static std::vector<std::string> g_ids;
std::string picture_id(int n) { return "poza-" + std::to_string(n); }
static int number(const std::string& id) { if (!id.starts_with("poza-") || id.size() > 8 || id.size() < 6) return 0; int n = 0; for (char c : id.substr(5)) { if (c < '0' || c > '9') return 0; n = n * 10 + c - '0'; } return id == picture_id(n) ? n : 0; }
static fs::path file_of(const fs::path& d, const std::string& id) { return d / L"poze" / (std::wstring(id.begin(), id.end()) + L".jpg"); }
void use_pictures(const fs::path& d) { g_dir = d; g_ids.clear(); std::error_code e; for (int n = 1; n <= 99 && int(g_ids.size()) < kMyPictures; ++n) if (fs::exists(file_of(d, picture_id(n)), e)) g_ids.push_back(picture_id(n)); }
const std::vector<std::string>& my_pictures() { return g_ids; } bool is_my_picture(const std::string& id) { return std::find(g_ids.begin(), g_ids.end(), id) != g_ids.end(); }
struct Shot { std::vector<uint32_t> px; int w = 0, h = 0; };
static Shot open_picture(const fs::path& f, int w, int h, bool fill) {  // fill: exact w × h; altfel cel mult atât, cu tot ce e în poză
  Shot s; (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); com_ptr<IWICImagingFactory> k; com_ptr<IWICBitmapDecoder> d; com_ptr<IWICBitmapFrameDecode> fr; UINT iw = 0, ih = 0;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(k.put()))) || FAILED(k->CreateDecoderFromFilename(f.c_str(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnDemand, d.put())) || FAILED(d->GetFrame(0, fr.put())) || FAILED(fr->GetSize(&iw, &ih)) || iw < 16 || ih < 16 || uint64_t(iw) * ih > 400'000'000) return s;
  int turn = 1; com_ptr<IWICMetadataQueryReader> q; if (SUCCEEDED(fr->GetMetadataQueryReader(q.put()))) for (auto p : {L"/app1/ifd/{ushort=274}", L"/ifd/{ushort=274}"}) { PROPVARIANT v; PropVariantInit(&v); if (SUCCEEDED(q->GetMetadataByName(p, &v)) && v.vt == VT_UI2) turn = v.uiVal; PropVariantClear(&v); if (turn != 1) break; }  // telefonul scrie în poză cum a fost ținut
  bool side = turn >= 5 && turn <= 8; float vw = float(side ? ih : iw), vh = float(side ? iw : ih), z = fill ? std::max(w / vw, h / vh) : std::min({1.f, w / vw, h / vh}); int sw = std::max(1, int(std::ceil(vw * z - .01f))), sh = std::max(1, int(std::ceil(vh * z - .01f)));
  static constexpr WICBitmapTransformOptions how[] = {WICBitmapTransformRotate0, WICBitmapTransformRotate0, WICBitmapTransformFlipHorizontal, WICBitmapTransformRotate180, WICBitmapTransformFlipVertical, WICBitmapTransformOptions(WICBitmapTransformRotate90 | WICBitmapTransformFlipHorizontal), WICBitmapTransformRotate90, WICBitmapTransformOptions(WICBitmapTransformRotate270 | WICBitmapTransformFlipHorizontal), WICBitmapTransformRotate270};
  com_ptr<IWICBitmapScaler> sc; com_ptr<IWICFormatConverter> cv; com_ptr<IWICBitmap> still; com_ptr<IWICBitmapFlipRotator> ro; if (FAILED(k->CreateBitmapScaler(sc.put())) || FAILED(sc->Initialize(fr.get(), UINT(side ? sh : sw), UINT(side ? sw : sh), WICBitmapInterpolationModeFant)) || FAILED(k->CreateFormatConverter(cv.put())) || FAILED(cv->Initialize(sc.get(), GUID_WICPixelFormat32bppBGR, WICBitmapDitherTypeNone, nullptr, 0, WICBitmapPaletteTypeCustom)) || FAILED(k->CreateBitmapFromSource(cv.get(), WICBitmapCacheOnLoad, still.put())) || FAILED(k->CreateBitmapFlipRotator(ro.put())) || FAILED(ro->Initialize(still.get(), how[turn >= 1 && turn <= 8 ? turn : 1]))) return s;
  WICRect r{0, 0, sw, sh}; if (fill) r = {(sw - w) / 2, (sh - h) / 2, w, h}; s.w = r.Width; s.h = r.Height; s.px.resize(size_t(s.w) * size_t(s.h)); if (FAILED(ro->CopyPixels(&r, UINT(s.w) * 4, UINT(s.px.size() * 4), reinterpret_cast<BYTE*>(s.px.data())))) return {}; for (auto& p : s.px) p |= 0xFF000000; return s;
}
std::vector<uint32_t> my_picture(const std::string& id, int w, int h) { return number(id) && w > 0 && h > 0 ? open_picture(file_of(g_dir, id), w, h, true).px : std::vector<uint32_t>(); }
int add_picture(const fs::path& f, const fs::path& d) {
  std::error_code e; int have = 0, free = 0; for (int n = 1; n <= 99; ++n) if (fs::exists(file_of(d, picture_id(n)), e)) ++have; else if (!free) free = n; if (have >= kMyPictures || !free) return 0; auto s = open_picture(f, kPictureSide, kPictureSide, false); if (s.px.empty()) return 0;
  fs::create_directories(d / L"poze", e); auto to = file_of(d, picture_id(free)), tmp = fs::path(to) += L".nou"; if (!save_jpg(tmp, s.px, s.w, s.h, .92f)) { fs::remove(tmp, e); return 0; } fs::rename(tmp, to, e); return e ? 0 : free; }
void drop_picture(const std::string& id) { if (!number(id)) return; std::error_code e; fs::remove(file_of(g_dir, id), e); use_pictures(fs::path(g_dir)); }
int picture_from(const std::wstring& f, const fs::path& d) {
  wchar_t exe[MAX_PATH]; GetModuleFileNameW(nullptr, exe, MAX_PATH); auto c = L"\"" + std::wstring(exe) + L"\" --poza \"" + f + L"\" \"" + d.wstring() + L"\""; STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{}; if (!CreateProcessW(exe, c.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) return 0; CloseHandle(pi.hThread);
  DWORD code = 0; if (WaitForSingleObject(pi.hProcess, 60'000) == WAIT_OBJECT_0) GetExitCodeProcess(pi.hProcess, &code); CloseHandle(pi.hProcess); return code <= 99 ? int(code) : 0; }
static constexpr int kCols = 6; static constexpr float kGapX = 12, kTileW = (kBacksW - 56 - (kCols - 1) * kGapX) / kCols, kTileH = kTileW * kBackPh / kBackPw;
static int rows_of(int n) { return (n + kCols - 1) / kCols; }
float backs_height() { return 86 + 26 + float(rows_of(int(my_pictures().size()) + 1)) * (kTileH + 12) + 34 + float(rows_of(int(backdrops().size()))) * (kTileH + 30) + 62; }
void build_backs(Ui& u, BacksView& v) {
  auto& c = u.c; auto& t = u.t; const float L = 28, W = kBacksW - 56; auto soft = with_alpha(t.ink, .82f); u.text(ro::kBackHead, {L, 18, 400, 34}, 22, 750); u.text(v.note.empty() ? std::wstring(ro::kBackKeep) : v.note, {L, 50, W - 260, 24}, 13, v.note.empty() ? 500 : 650, v.note.empty() ? soft : t.high); u.toggle({L + W - 250, 22, 250, 34}, ro::kBackAll, v.all, v.for_all);
  auto tile = [&](RectF r, const std::string& id, const std::wstring& name, bool mine) {
    auto& p = v.pics[id]; if (p.empty()) p = mine ? my_picture(id, kBackPw, kBackPh) : draw_backdrop(id, kBackPw, kBackPh); if (p.empty()) p.assign(size_t(kBackPw) * kBackPh, 0xFF202830); bool on = v.now == id, hot = u.hot(); c.picture(p.data(), kBackPw, kBackPh, r, 1, 12); c.stroke(r, 12, on ? t.mark : with_alpha(t.ink, hot ? .75f : .26f), on ? 3.f : 1.3f);
    if (on) { Pt m{r.x + 15, r.y + 15}; c.circle(m, 9.5f, t.pick); Pt q[] = {{m.x - 4.2f, m.y}, {m.x - 1.2f, m.y + 3.2f}, {m.x + 4.2f, m.y - 3}}; c.path(q, t.on_pick, 2); } u.area(r, name, [f = v.pick, id] { if (f) f(id); }); };
  float y = 86; u.text(ro::kBackMine, {L, y, W, 22}, 14, 700); y += 26; auto at = [&](int i, float step) { return RectF{L + float(i % kCols) * (kTileW + kGapX), y + float(i / kCols) * step, kTileW, kTileH}; };
  { auto r = at(0, kTileH + 12); bool hot = u.hot(); c.fill(r, 12, with_alpha(t.mark, hot ? .26f : .14f)); c.stroke(r, 12, with_alpha(t.mark, hot ? 1.f : .7f), 1.5f); Pt m{r.x + r.w / 2, r.y + r.h / 2 - 9}; if (v.busy) for (int i = -1; i < 2; ++i) c.circle({m.x + float(i) * 11, m.y}, 3, t.mark); else { c.line({m.x - 9, m.y}, {m.x + 9, m.y}, t.mark, 2.4f); c.line({m.x, m.y - 9}, {m.x, m.y + 9}, t.mark, 2.4f); } u.text(ro::kBackAdd, {r.x + 4, r.y + r.h - 28, r.w - 8, 20}, 13, 650, t.ink, Align::Center); u.area(r, ro::kBackAdd, v.add); }
  auto& mine = my_pictures(); for (size_t i = 0; i < mine.size(); ++i) { auto r = at(int(i) + 1, kTileH + 12); tile(r, mine[i], std::wstring(ro::kBackMine) + L" " + std::to_wstring(i + 1), true); RectF x{r.x + r.w - 25, r.y + 4, 21, 21}; bool hot = u.hot(); Pt m{x.x + x.w / 2, x.y + x.h / 2}; c.circle(m, 9.5f, hot ? 0xE0453CFF : 0x000000A0); c.line({m.x - 3.2f, m.y - 3.2f}, {m.x + 3.2f, m.y + 3.2f}, 0xFFFFFFFF, 1.6f); c.line({m.x + 3.2f, m.y - 3.2f}, {m.x - 3.2f, m.y + 3.2f}, 0xFFFFFFFF, 1.6f); u.area(x, std::wstring(ro::kBackDrop) + L" " + std::to_wstring(i + 1), [f = v.remove, id = mine[i]] { if (f) f(id); }); }
  y += float(rows_of(int(mine.size()) + 1)) * (kTileH + 12) + 4; u.text(ro::kBackOurs, {L, y, W, 22}, 14, 700); y += 26; int n = 0; for (auto& b : backdrops()) { auto r = at(n++, kTileH + 30); tile(r, b.id, b.name, false); u.text(b.name, {r.x, r.y + r.h + 3, r.w, 20}, 12.5f, v.now == b.id ? 700 : 500, v.now == b.id ? t.mark : soft, Align::Center); }
  float b = c.h() - 54; u.choice({L, b, 200, 34}, ro::kBackTheme, !v.own, [f = v.pick] { if (f) f(""); }); u.choice({L + 212, b, 200, 34}, ro::kBackWin, v.now.empty(), [f = v.pick] { if (f) f("windows"); }); u.button({L + W - 130, b, 130, 34}, ro::kDone, true, v.close);
}
