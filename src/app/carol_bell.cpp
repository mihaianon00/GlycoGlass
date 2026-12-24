// SPDX-License-Identifier: GPL-3.0-only
#include "app/carol_bell.h"
#include "app/christmas.h"
#include "app/desktop_watch.h"
#include "core/strings_ro.h"
#include <dcomp.h>
#include <dwmapi.h>
#include <winrt/base.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <format>
using winrt::check_hresult; using winrt::com_ptr; static constexpr UINT_PTR kCalm = 1, kFresh = 2; static constexpr float kTurn = 1.25f, kPi2 = 6.2831853f, kKnot = 62;  // kTurn: secunde pentru un du-te-vino; kKnot: unde e nodul fundei
using Stop = std::pair<float, uint32_t>;
static bool garden(const Theme& t) { return t.id == "flori"; }
static void leaf(Canvas& c, Pt at, float deg, float k) { c.push(at, k, deg); static const Stop g[] = {{0.f, 0x3FA35EFF}, {1.f, 0x14532FFF}}; c.shape("M0 0Q6 -11 14 -7Q19 -15 27 -8Q34 -12 44 0Q34 12 27 8Q19 15 14 7Q6 11 0 0Z", g, -12, 12); c.line({3, 0}, {38, 0}, 0xBFE8C8AA, 1.2f); c.pop(); }
static void fir(Canvas& c, Pt at, float deg) { c.push(at, 1, deg); c.line({0, 0}, {46, 0}, 0x5A3A22FF, 2.4f); for (int i = 0; i < 11; ++i) { float x = 4 + i * 4.f, l = 13 - i * .7f; c.line({x, 0}, {x + 8, -l}, i % 2 ? 0x2C7A49FF : 0x1D5C38FF, 2); c.line({x, 0}, {x + 8, l}, i % 2 ? 0x1D5C38FF : 0x2C7A49FF, 2); } c.pop(); }
static void bow(Canvas& c) {  // nodul e în 0,0
  static const Stop red[] = {{0.f, 0xFF5A5CFF}, {.5f, 0xD8232EFF}, {1.f, 0x8E0F1AFF}}, deep[] = {{0.f, 0x9A121DFF}, {1.f, 0x5E0710FF}}; fir(c, {-4, 2}, 158); fir(c, {4, 2}, 22); fir(c, {-2, 3}, 196); fir(c, {2, 3}, -16); leaf(c, {-6, 6}, 142, .74f); leaf(c, {6, 6}, 38, .74f);
  c.shape("M-3 3L-30 40L-18 38L-12 48L7 8Z", red, 0, 48); c.shape("M3 3L30 40L18 38L12 48L-7 8Z", red, 0, 48);
  for (float k : {-1.f, 1.f}) { auto d = k < 0 ? "M0 0C-10 -22 -46 -30 -50 -6C-52 16 -18 16 0 0Z" : "M0 0C10 -22 46 -30 50 -6C52 16 18 16 0 0Z"; c.shape(d, red, -24, 14); c.shape(k < 0 ? "M-8 -1C-18 -13 -38 -16 -40 -5C-40 6 -20 7 -8 -1Z" : "M8 -1C18 -13 38 -16 40 -5C40 6 20 7 8 -1Z", deep, -14, 6); c.shape(k < 0 ? "M-12 -14Q-30 -25 -44 -15" : "M12 -14Q30 -25 44 -15", 0, 0xFFFFFF88, 2); }
  c.fill({-9, -10, 18, 20}, 6, 0xC11C28FF); c.fill({-6, -8, 6, 12}, 3, 0xFF7A7ACC); for (Pt p : {Pt{-15, 13}, Pt{-6, 17}, Pt{13, 14}}) { static const Stop b[] = {{0.f, 0xFF8A80FF}, {.5f, 0xE02530FF}, {1.f, 0x8A0D16FF}}; c.ball(p, 5, b, {-.35f, -.35f}, 1.2f); }
}
static const Stop kGold[] = {{0.f, 0xFFF3B8FF}, {.28f, 0xFFD25AFF}, {.62f, 0xE09A1EFF}, {1.f, 0xA9660DFF}}, kRim[] = {{0.f, 0xFFF0B0FF}, {.45f, 0xF0B437FF}, {1.f, 0x8C520AFF}}, kBall[] = {{0.f, 0xFFF3C0FF}, {.55f, 0xE3A128FF}, {1.f, 0x7A460AFF}};
static void tongue(Canvas& c, float deg) { c.push({0, 8}, 1, deg); c.line({0, 60}, {0, 88}, 0x8C520AFF, 4); c.ball({0, 92}, 10, kBall, {-.35f, -.4f}, 1.25f); c.pop(); }  // limba clopotului, agățat în 0,0
static void bell(Canvas& c, const BellLook& l) {
  c.ring({0, 2}, 7, 0xE8AE34FF, 3.6f); constexpr auto body = "M0 6C24 6 34 22 37 44C39 62 45 72 56 82Q0 96 -56 82C-45 72 -39 62 -37 44C-34 22 -24 6 0 6Z"; c.shape(body, kGold, 6, 84); c.shape("M22 12C34 22 36 40 38 54C40 66 46 74 56 82L30 82C28 60 30 34 22 12Z", 0x7A3F0038); c.shape("M-22 16C-31 26 -33 44 -35 58C-37 66 -41 73 -46 78L-34 78C-27 62 -28 36 -16 14Z", 0xFFFFFF8C);
  c.shape("M-38 52Q0 62 38 52", 0, 0xFFF2BFCC, 1.6f); c.shape("M-41 63Q0 74 41 63", 0, 0x8A500AAA, 1.6f); c.shape("M-62 86Q-62 78 -54 78Q0 88 54 78Q62 78 62 86Q62 92 55 93Q0 103 -55 93Q-62 92 -62 86Z", kRim, 78, 101); c.shape("M-54 82Q0 92 54 82", 0, 0xFFFFFFAA, 1.8f);
  c.shape("M-31 24Q-33 8 -14 5Q0 0 14 5Q33 8 31 24Q26 18 21 23Q16 31 10 22Q4 17 0 26Q-5 33 -10 23Q-16 17 -20 25Q-26 30 -31 24Z", 0xFFFFFFFF, 0xC9DCF4FF, 1);
  Pt m{0, 52}; c.circle(m, 19.5f, l.hot ? 0xFFFFFFFF : 0xFFF8E6FF); c.ring(m, 19.5f, 0xA8630CFF, 2); constexpr uint32_t ink = 0xB3131FFF; if (l.playing) { c.fill({-8, 43, 6, 18}, 2, ink); c.fill({2, 43, 6, 18}, 2, ink); } else c.shape("M-6 42Q-6 40 -4 41L10 50.5Q12 52 10 53.5L-4 63Q-6 64 -6 62Z", ink);
}
static void ribbon(Canvas& c) { static const Stop side[] = {{0.f, 0xB01520FF}, {1.f, 0xE2303AFF}}; c.vertical({-7, 0, 14, kKnot}, side); c.fill({-7, 0, 2, kKnot}, 0, 0xF6C65AFF); c.fill({5, 0, 2, kKnot}, 0, 0xF6C65AFF); c.fill({-3, 0, 2.4f, kKnot}, 0, 0xFFFFFF4D); }
static void label(Canvas& c, const Theme& t, const BellLook& l) {
  RectF p{14, 196, kBellW - 28, 44}; c.fill(p, 14, with_alpha((t.glass << 8) | 0xFF, l.hot ? .96f : .84f)); c.stroke(p, 14, with_alpha(garden(t) ? 0xE58BB2FF : 0xF6C65AFF, l.hot ? .95f : .6f), 1.2f); c.text(garden(t) ? ro::kGardenSong : ro::kSong, {p.x, p.y + 4, p.w, 19}, {13.5f, t.ink, 750, Align::Center}); c.text(l.playing ? ro::kBellStop : ro::kBellPlay, {p.x, p.y + 21, p.w, 18}, {12.5f, with_alpha(t.ink, .9f), 550, Align::Center}); }
// Tema Flori: în locul clopoțelului, o floare agățată de o rămurică, cu fundă de satin. Aceleași bucăți, același legănat.
static void satin(Canvas& c) {
  static const Stop pink[] = {{0.f, 0xFFC4DBFF}, {.5f, 0xF48BB6FF}, {1.f, 0xD95A92FF}}, deep[] = {{0.f, 0xC94F88FF}, {1.f, 0x9B356BFF}}; leaf(c, {-6, 6}, 150, .66f); leaf(c, {6, 6}, 30, .66f); leaf(c, {-5, 2}, 196, .52f); leaf(c, {5, 2}, -16, .52f);
  c.shape("M-3 3C-10 20 -26 28 -27 44L-17 39L-12 49C-10 32 2 22 6 8Z", pink, 0, 48); c.shape("M3 3C10 20 26 28 27 44L17 39L12 49C10 32 -2 22 -6 8Z", pink, 0, 48);
  for (float k : {-1.f, 1.f}) { c.shape(k < 0 ? "M0 0C-9 -20 -40 -27 -44 -6C-46 14 -16 14 0 0Z" : "M0 0C9 -20 40 -27 44 -6C46 14 16 14 0 0Z", pink, -22, 12); c.shape(k < 0 ? "M-8 -1C-16 -12 -33 -14 -35 -5C-35 5 -18 6 -8 -1Z" : "M8 -1C16 -12 33 -14 35 -5C35 5 18 6 8 -1Z", deep, -12, 6); c.shape(k < 0 ? "M-11 -13Q-26 -22 -38 -13" : "M11 -13Q26 -22 38 -13", 0, 0xFFFFFFB0, 1.8f); } static const Stop pearl[] = {{0.f, 0xFFFFFFFF}, {.6f, 0xFFE3EFFF}, {1.f, 0xE2A8C4FF}}; c.ball({0, 0}, 8, pearl, {-.35f, -.4f}, 1.25f); }
static void vine(Canvas& c) { c.shape("M0 0C7 14 -7 30 0 46Q3 54 0 62", 0, 0x4E9A5BFF, 3.4f); c.shape("M-1 0C6 14 -8 30 -1 46", 0, 0xB6E3B4A0, 1.1f); for (auto [y, d] : {std::pair{12.f, 28.f}, {26.f, 152.f}, {41.f, 20.f}}) leaf(c, {0, y}, d, .40f); }
static void blossom(Canvas& c, const BellLook& l) {
  Pt m{0, 52}; auto ring = [&](int n, float turn, float in, float L, float w, const Stop (&s)[2]) { for (int i = 0; i < n; ++i) { float d = turn + 360.f / float(n) * float(i); c.push(m, 1, d); c.shape(std::format("M0 {}C{} {} {} {} 0 {}C{} {} {} {} 0 {}Z", -in, -w, -in - L * .28f, -w * .9f, -in - L * .90f, -in - L, w * .9f, -in - L * .90f, w, -in - L * .28f, -in), s, -in - L, -in); c.line({0, -in - 4}, {0, -in - L * .62f}, 0xFFFFFF70, 1.2f); c.pop(); } };
  static const Stop rose[] = {{0.f, 0xF27FB2FF}, {1.f, 0xFFD6E6FF}}, lilac[] = {{0.f, 0xB59AF2FF}, {1.f, 0xEDE3FFFF}}, blush[] = {{0.f, 0xFFA9CBFF}, {1.f, 0xFFF1F6FF}}; ring(9, 0, 9, 49, 17, rose); ring(9, 20, 9, 40, 14, lilac); ring(12, 8, 9, 27, 9, blush);
  c.circle(m, 20.5f, l.hot ? 0xFFFFFFFF : 0xFFF8FBFF); c.ring(m, 20.5f, 0xF2B544FF, 2.2f); for (int i = 0; i < 16; ++i) { float a = kPi2 * float(i) / 16; c.circle({m.x + 24 * std::cos(a), m.y + 24 * std::sin(a)}, 1.7f, 0xF7C95CFF); } constexpr uint32_t ink = 0xB02E6CFF; if (l.playing) { c.fill({-8, 43, 6, 18}, 3, ink); c.fill({2, 43, 6, 18}, 3, ink); } else c.shape("M-6 42Q-6 40 -4 41L10 50.5Q12 52 10 53.5L-4 63Q-6 64 -6 62Z", ink); }
static void pendant(Canvas& c, float deg) { static const Stop pearl[] = {{0.f, 0xFFFFFFFF}, {.6f, 0xFFDCEBFF}, {1.f, 0xD98FB4FF}}; c.push({0, 8}, 1, deg); c.line({0, 60}, {0, 98}, 0xE9A9C6FF, 1.6f); c.ball({0, 93}, 3.2f, pearl, {-.35f, -.4f}, 1.25f); c.shape("M0 97C6 104 6 112 0 112C-6 112 -6 104 0 97Z", pearl, 97, 112); c.pop(); }
static constexpr float kMid = kBellW / 2, kHang = kKnot + 10, kLate = .55f, kLast = 1.4f, kSway[] = {2.2f, 9, 9};  // panglica, clopotul și limba lui: cât se leagănă și cu cât întârzie una după alta
void draw_bell(Canvas& c, const Theme& t, const BellLook& l, BellPart q) {
  float a = std::clamp(l.swing, 0.f, 1.f), x = kPi2 * l.time / kTurn; auto at = [&](int i, float late) { return a * kSway[i] * std::sin(x - late); }; bool all = q == BellPart::All;
  if (q == BellPart::Note) { c.glyph(0xEC4F, {0, 0, 28, 28}, 18, garden(t) ? 0xD9578FFF : 0xFFE7A0FF); return; } if ((all || q == BellPart::Base) && l.playing) c.glow({kMid, 118}, 76, garden(t) ? 0xFFFFFFB0 : with_alpha(0xFFD25AFF, .36f));
  if (q == BellPart::Base) { c.fill({kMid - 56, 40, 112, 60}, 20, 0x00000001); c.fill({kMid - 62, 90, 124, 90}, 30, 0x00000001); }
  c.push({kMid, 0}, 1, at(0, 0)); if (all || q == BellPart::Ribbon) garden(t) ? vine(c) : ribbon(c); c.push({0, kHang}, 1, at(1, kLate)); if (all || q == BellPart::Tongue) garden(t) ? pendant(c, at(2, kLast)) : tongue(c, at(2, kLast)); if (all || q == BellPart::Body) garden(t) ? blossom(c, l) : bell(c, l); c.pop(); if (all || q == BellPart::Bow) { c.push({0, kKnot}, garden(t) ? .80f : .92f); garden(t) ? satin(c) : bow(c); c.pop(); } c.pop();
  if (all && l.playing) for (int i = 0; i < 4; ++i) { float z = l.time / 2.6f + i * .25f; z -= std::floor(z); c.glyph(0xEC4F, {kMid + (i % 2 ? 72.f : -72.f) - 14, 150 - z * 104, 28, 28}, 18, with_alpha(garden(t) ? 0xD9578FFF : 0xFFE7A0FF, std::min(1.f, z * 5) * std::min(1.f, (1 - z) * 3))); }
  if ((all || q == BellPart::Base) && l.label) label(c, t, l);
}
// Legănatul: bucățile se desenează o singură dată, iar mișcarea o face placa video după o formulă. Programul doarme cât cântă clopoțelul.
struct CarolBell::Stage {
  HWND h = nullptr; com_ptr<IDCompositionDevice> dev; com_ptr<IDCompositionTarget> to; com_ptr<IDCompositionVisual> root, body; com_ptr<IDCompositionRotateTransform> rot[3]; com_ptr<IUnknown> face[2]; std::vector<com_ptr<IDCompositionVisual>> notes; std::vector<std::unique_ptr<Layered>> art; int pw, ph; float k; ULONGLONG born = 0;
  com_ptr<IUnknown> sprite(int w, int hh, std::function<void(Canvas&)> f) { auto l = std::make_unique<Layered>(); if (!l->create(L"", WS_EX_TRANSPARENT | WS_EX_NOACTIVATE, {0, 0, w, hh}, nullptr)) winrt::throw_last_error(); BOOL on = TRUE; check_hresult(DwmSetWindowAttribute(l->hwnd(), DWMWA_CLOAK, &on, sizeof on)); { Canvas c(w, hh, k, L"Segoe UI"); f(c); l->present(c, {0, 0}); } l->show(true); com_ptr<IUnknown> r; check_hresult(dev->CreateSurfaceFromHwnd(l->hwnd(), r.put())); art.push_back(std::move(l)); return r; }
  com_ptr<IDCompositionVisual> visual(IUnknown* what, IDCompositionVisual* in) { com_ptr<IDCompositionVisual> v; check_hresult(dev->CreateVisual(v.put())); if (what) check_hresult(v->SetContent(what)); v->SetBitmapInterpolationMode(DCOMPOSITION_BITMAP_INTERPOLATION_MODE_LINEAR); check_hresult(in->AddVisual(v.get(), FALSE, nullptr)); return v; }
  void hinge(int i, IDCompositionVisual* v, float y) { check_hresult(dev->CreateRotateTransform(rot[i].put())); rot[i]->SetCenterX(kMid * k); rot[i]->SetCenterY(y * k); check_hresult(v->SetTransform(rot[i].get())); }
  Stage(RectI r, float scale, const Theme& t) : pw(r.w), ph(r.h), k(scale) {
    static ATOM a = [] { WNDCLASSW c{}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"DL-clopot"; return RegisterClassW(&c); }(); (void)a;
    h = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST, L"DL-clopot", L"Leagan", WS_POPUP, r.x, r.y, r.w, r.h, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr); if (!h) winrt::throw_last_error(); SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA);
    try {
      static auto make = reinterpret_cast<HRESULT(WINAPI*)(IUnknown*, REFIID, void**)>(reinterpret_cast<void*>(GetProcAddress(LoadLibraryExW(L"dcomp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), "DCompositionCreateDevice"))); if (!make) winrt::throw_hresult(E_NOTIMPL);
      check_hresult(make(nullptr, IID_PPV_ARGS(dev.put()))); check_hresult(dev->CreateTargetForHwnd(h, TRUE, to.put())); check_hresult(dev->CreateVisual(root.put())); check_hresult(to->SetRoot(root.get()));
      auto part = [&](BellPart q, bool playing = true) { return sprite(pw, ph, [&](Canvas& c) { draw_bell(c, t, {playing, false, false, 0, 0}, q); }); }; auto rib = visual(part(BellPart::Ribbon).get(), root.get()); hinge(0, rib.get(), 0); auto all = visual(nullptr, rib.get()); hinge(1, all.get(), kHang); auto tong = visual(part(BellPart::Tongue).get(), all.get()); hinge(2, tong.get(), kHang + 8); face[0] = part(BellPart::Body); face[1] = part(BellPart::Body, false); body = visual(face[0].get(), all.get()); visual(part(BellPart::Bow).get(), rib.get());
      int n = int(28 * k); auto note = sprite(n, n, [&](Canvas& c) { draw_bell(c, t, {}, BellPart::Note); }); for (int i = 0; i < 4; ++i) { auto v = visual(note.get(), root.get()); v->SetOffsetX(std::round((kMid + (i % 2 ? 72.f : -72.f) - 14) * k)); rise(v.get(), i * .65f); notes.push_back(v); }
      start(); check_hresult(dev->Commit());
    } catch (...) { root = body = nullptr; notes.clear(); to = nullptr; dev = nullptr; art.clear(); DestroyWindow(h); throw; }
  }
  ~Stage() { notes.clear(); for (auto& r : rot) r = nullptr; for (auto& f : face) f = nullptr; body = root = nullptr; to = nullptr; dev = nullptr; art.clear(); DestroyWindow(h); }
  com_ptr<IDCompositionAnimation> track() { com_ptr<IDCompositionAnimation> a; check_hresult(dev->CreateAnimation(a.put())); return a; }
  void rise(IDCompositionVisual* v, float wait) {  // o notă urcă, se topește și o ia de la capăt
    constexpr float T = 2.6f; auto y = track(), o = track(); com_ptr<IDCompositionEffectGroup> g; check_hresult(dev->CreateEffectGroup(g.put())); if (wait > 0) { y->AddCubic(0, 150 * k, 0, 0, 0); o->AddCubic(0, 0, 0, 0, 0); }
    y->AddCubic(wait, 150 * k, -104 * k / T, 0, 0); y->AddRepeat(wait + T, T); o->AddCubic(wait, 0, 5 / T, 0, 0); o->AddCubic(wait + T * .2f, 1, 0, 0, 0); o->AddCubic(wait + T * .667f, 1, -3 / T, 0, 0); o->AddRepeat(wait + T, T); check_hresult(v->SetOffsetY(y.get())); check_hresult(g->SetOpacity(o.get())); check_hresult(v->SetEffect(g.get())); }
  static float wait(int i) { return (i == 0 ? 0 : i == 1 ? kLate : kLast) / kPi2 * kTurn; }
  void start() { born = GetTickCount64(); for (int i = 0; i < 3; ++i) { auto a = track(); if (i) a->AddCubic(0, 0, 0, 0, 0); a->AddSinusoidal(wait(i), 0, kSway[i], 1 / kTurn, 0); check_hresult(rot[i]->SetAngle(a.get())); } }
  int calm() {  // muzica s-a oprit: se mai leagănă de câteva ori, tot mai puțin. Întoarce după câte milisecunde stă
    float now = float(GetTickCount64() - born) / 1000, longest = 0; for (int i = 0; i < 3; ++i) { auto a = track(); float p = std::max(0.f, now - wait(i)) / kTurn * 2, left = (std::floor(p) + 1 - p) * kTurn / 2, amp = kSway[i], at = left; a->AddSinusoidal(0, 0, amp, 1 / kTurn, p * 180); float side = int(std::floor(p)) % 2 ? 1.f : -1.f; for (int n = 0; n < 4; ++n) { amp *= .52f; a->AddSinusoidal(at, 0, amp, 1 / kTurn, side > 0 ? 0.f : 180.f); side = -side; at += kTurn / 2; } a->End(at, 0); longest = std::max(longest, at); check_hresult(rot[i]->SetAngle(a.get())); }
    check_hresult(body->SetContent(face[1].get())); for (auto& v : notes) root->RemoveVisual(v.get()); notes.clear(); check_hresult(dev->Commit()); return int(longest * 1000) + 60; }
};
CarolBell::CarolBell(BellEvents e) : ev_(std::move(e)) {} CarolBell::~CarolBell() { close(); }
void CarolBell::set(bool on, bool playing, float at, const Theme& t, bool still, HWND below) {
  bool other = t.id != t_.id || t.glass != t_.glass, turned = playing != rules_.playing; if (!on && !playing) { close(); return; } rules_.on = on; rules_.playing = playing; look_.playing = playing; t_ = t; still_ = still; at_ = at; below_ = below; if (!down_) place();
  if (other) st_.reset(); if (turned && w_.hwnd() && !playing) { rules_.fresh = true; SetTimer(w_.hwnd(), kFresh, 6000, nullptr); } else if (playing) rules_.fresh = false; bool had = st_ != nullptr; decide(); if (seen_ && turned && !playing) swing(false); else if (seen_ && playing && (!st_ || (turned && had))) swing(true); if ((turned || other) && seen_) draw();
}
void CarolBell::place() {
  s_ = scale_at({0, 0}); auto m = monitor_at({0, 0}); int w = int(kBellW * s_), h = int(kBellH * s_); float mid = at_ < 0 ? m.w - kBellSide * s_ : at_ * m.w; full_ = {m.x + std::clamp(int(mid) - w / 2, 0, std::max(0, m.w - w)), m.y, w, h};
}
void CarolBell::around(bool covered, bool blocked) { bool same = covered == rules_.covered && blocked == rules_.blocked; rules_.covered = covered; rules_.blocked = blocked; if (same) level(); else decide(); }
void CarolBell::close() { st_.reset(); w_.destroy(); rules_.on = rules_.playing = rules_.fresh = seen_ = down_ = look_.hot = look_.playing = false; }
void CarolBell::decide() {
  bool see = rules_.visible(), tiny = rules_.tiny(); float k = tiny ? kBellSmall : 1; int w = int(full_.w * k), h = int((tiny ? 196 : kBellH) * s_ * k); RectI r{full_.x + (full_.w - w) / 2, full_.y, w, h}; bool other = !(r == rc_) || tiny != small_; rc_ = r; small_ = tiny; look_.label = !tiny;
  if (!see) { st_.reset(); if (seen_) { w_.show(false); seen_ = false; } return; } if (!w_.hwnd()) w_.create(L"Clopotel", WS_EX_NOACTIVATE, rc_, [this](HWND q, UINT u, WPARAM x, LPARAM l) { return msg(q, u, x, l); });
  if (other) st_.reset(); bool fresh = !seen_ || other; if (fresh && rules_.playing) swing(true); if (fresh) { draw(); w_.show(true); seen_ = true; } level();
}
void CarolBell::level() {  // cât cântă, peste ferestre și sub bara de sus; când tace, pe birou, ca panourile
  HWND h = w_.hwnd(); if (!h || !seen_) return; constexpr UINT f = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE; bool top = (GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
  if (rules_.above() || under_desktop(h)) { if (!top) { SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, f); if (below_) SetWindowPos(h, below_, 0, 0, 0, 0, f); } } else { if (top) SetWindowPos(h, HWND_NOTOPMOST, 0, 0, 0, 0, f); SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, f); }
  if (st_) { HWND up = GetWindow(h, GW_HWNDPREV); if (up != st_->h) { SetWindowPos(st_->h, rules_.above() ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, f); SetWindowPos(st_->h, up ? up : HWND_TOP, 0, 0, 0, 0, f); } }
}
void CarolBell::swing(bool on) {  // fără placă video potrivită, clopoțelul stă, dar merge la fel
  if (still_ || !w_.hwnd()) return; KillTimer(w_.hwnd(), kCalm); try { if (on) { if (!st_) { st_ = std::make_unique<Stage>(rc_, s_ * (small_ ? kBellSmall : 1), t_); draw(); ShowWindow(st_->h, SW_SHOWNOACTIVATE); level(); } else { st_.reset(); swing(true); } } else if (st_) SetTimer(w_.hwnd(), kCalm, UINT(st_->calm()), nullptr); } catch (...) { st_.reset(); draw(); }
}
void CarolBell::draw() { if (!w_.hwnd()) return; float k = small_ ? kBellSmall : 1; Canvas c(rc_.w, rc_.h, s_ * k, t_.font); draw_bell(c, t_, look_, st_ ? BellPart::Base : BellPart::All); w_.present(c, {rc_.x, rc_.y}); }
std::optional<LRESULT> CarolBell::msg(HWND h, UINT m, WPARAM w, LPARAM) {
  switch (m) { case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_CLOSE: return 0; case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, IDC_HAND)); return TRUE; case WM_MOUSELEAVE: look_.hot = false; draw(); return 0;
    case WM_TIMER: KillTimer(h, w); if (w == kCalm) { st_.reset(); draw(); } else if (w == kFresh) { rules_.fresh = false; decide(); } return 0;
    case WM_LBUTTONDOWN: down_ = true; moved_ = false; GetCursorPos(&from_); x0_ = full_.x; SetCapture(h); return 0; case WM_CAPTURECHANGED: down_ = false; return 0;
    case WM_MOUSEMOVE: { if (!look_.hot) { look_.hot = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); draw(); } if (!down_ || !(w & MK_LBUTTON)) return 0; POINT p; GetCursorPos(&p); if (!moved_ && std::abs(p.x - from_.x) < int(7 * s_)) return 0; moved_ = true; auto o = monitor_at({0, 0}); full_.x = std::clamp(int(x0_ + p.x - from_.x), o.x, o.x + o.w - full_.w); rc_.x = full_.x + (full_.w - rc_.w) / 2; for (HWND q : {h, st_ ? st_->h : nullptr}) if (q) SetWindowPos(q, nullptr, rc_.x, rc_.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_LBUTTONUP: { if (!down_) return 0; bool moved = moved_; down_ = moved_ = false; ReleaseCapture(); auto o = monitor_at({0, 0}); if (moved) { at_ = float(full_.x - o.x + full_.w / 2) / float(o.w); if (ev_.moved) ev_.moved(at_); } else if (ev_.toggle) ev_.toggle(); return 0; }
    case WM_RBUTTONUP: { POINT p; GetCursorPos(&p); if (ev_.menu) ev_.menu(p); return 0; } }
  return {};
}
