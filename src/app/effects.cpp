// SPDX-License-Identifier: GPL-3.0-only
#include "app/effects.h"
#include "app/christmas.h"
#include "app/hud_fun.h"
#include "app/hud_view.h"
#include <dcomp.h>
#include <dwmapi.h>
#include <winrt/base.h>
#include <algorithm>
#include <cmath>
#include <thread>
#pragma comment(lib, "dwmapi")
using winrt::com_ptr; using winrt::check_hresult;
static constexpr float kFlurryW = 230, kFlurryH = 250, kWave = 2.4f, kWaveEvery = 13; static constexpr int kInFlurry = 5, kFlurries = 4, kGlowSteps = 6;
int flurry_count(int amount, float w, float h) { static const int n[] = {9, 20, 36}; return std::max(2, int(n[std::clamp(amount, 0, 2)] * std::clamp(w * h / (1536.f * 960.f), .5f, 2.f))); }
float fall_at(float y0, float v, float t, float h, float size) { return std::fmod(y0 + size + v * t, h + size) - size; }
float wave_at(float t) { float k = std::fmod(t, kWaveEvery); return k < kWave ? 13 * std::sin(6.2831853f * 1.25f * k) : 0; }
struct Effects::Stage {
  HWND h = nullptr; com_ptr<IDCompositionDevice> dev; com_ptr<IDCompositionTarget> to; com_ptr<IDCompositionVisual> root; std::vector<std::unique_ptr<Layered>> art; uint32_t q = 77; float s; int fps; ULONGLONG born = GetTickCount64();
  struct Sprite { com_ptr<IUnknown> face; float w, h; }; struct Flurry { com_ptr<IDCompositionVisual> v; float x, y, speed, size, swing, rate, phase; }; int kind = 1;
  std::vector<Flurry> snowing; std::vector<com_ptr<IDCompositionVisual>> arcs; std::vector<Sprite> glow; int glow_at = -1; com_ptr<IDCompositionRotateTransform> arm; float arm_at = 0; std::thread run; HANDLE halt = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  explicit Stage(const FxPlan& p) : s(p.s), fps(std::clamp(p.fps, 5, 60)), kind(p.kind) {
    static ATOM a = [] { WNDCLASSW c{}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"DL-efecte"; return RegisterClassW(&c); }(); (void)a; auto& m = p.mon;
    h = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"DL-efecte", L"Efecte", WS_POPUP, m.x, m.y, m.w, m.h, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr); if (!h) winrt::throw_last_error(); SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA);
    try {
      static auto make = reinterpret_cast<HRESULT(WINAPI*)(IUnknown*, REFIID, void**)>(reinterpret_cast<void*>(GetProcAddress(LoadLibraryExW(L"dcomp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), "DCompositionCreateDevice"))); if (!make) winrt::throw_hresult(E_NOTIMPL);
      check_hresult(make(nullptr, IID_PPV_ARGS(dev.put()))); check_hresult(dev->CreateTargetForHwnd(h, TRUE, to.put())); check_hresult(dev->CreateVisual(root.put())); check_hresult(to->SetRoot(root.get()));
      if (p.show.lights) lights(p); if (p.show.santa) santa(p); if (p.show.snow) snow(p); step(0); check_hresult(dev->Commit());
    } catch (...) { DestroyWindow(h); CloseHandle(halt); throw; }
  }
  ~Stage() { rest(); snowing.clear(); arcs.clear(); glow.clear(); arm = nullptr; root = nullptr; to = nullptr; dev = nullptr; art.clear(); DestroyWindow(h); CloseHandle(halt); }
  float dice() { q = uint32_t(uint64_t(q) * 16807 % 2147483647); return float(q) / 2147483647.f; }
  template <class F> Sprite sprite(float w, float hh, F draw) {  // desenul stă într-o fereastră mică și ascunsă, din care Windows ia imaginea
    int pw = int(std::ceil(w * s)), ph = int(std::ceil(hh * s)); auto l = std::make_unique<Layered>(); if (!l->create(L"", WS_EX_TRANSPARENT | WS_EX_NOACTIVATE, {0, 0, pw, ph}, nullptr)) winrt::throw_last_error();
    BOOL on = TRUE; check_hresult(DwmSetWindowAttribute(l->hwnd(), DWMWA_CLOAK, &on, sizeof on)); { Canvas c(pw, ph, s, L"Segoe UI"); draw(c); l->present(c, {0, 0}); } l->show(true); Sprite r{nullptr, w, hh}; check_hresult(dev->CreateSurfaceFromHwnd(l->hwnd(), r.face.put())); art.push_back(std::move(l)); return r;
  }
  com_ptr<IDCompositionVisual> put(const Sprite& a, float x, float y) { com_ptr<IDCompositionVisual> v; check_hresult(dev->CreateVisual(v.put())); check_hresult(v->SetContent(a.face.get())); v->SetBitmapInterpolationMode(DCOMPOSITION_BITMAP_INTERPOLATION_MODE_LINEAR); v->SetOffsetX(std::round(x * s)); v->SetOffsetY(std::round(y * s)); check_hresult(root->AddVisual(v.get(), FALSE, nullptr)); return v; }
  void lights(const FxPlan& p) {  // un singur arc, desenat de câteva ori cu altă strălucire; arcele îl folosesc pe rând
    float W = p.mon.w / s; auto all = bulbs(W); int n = int(all.size() / 5); if (!n) return; float a = W / n; all.resize(5);
    for (int k = 0; k < kGlowSteps; ++k) glow.push_back(sprite(a, kLightsH, [&](Canvas& c) { draw_wire(c, W); for (int i = 0; i < 5; ++i) { c.glow(all[i].at, 22, with_alpha(all[i].color, .34f + .28f * std::sin(6.2831853f * (float(k) / kGlowSteps + i * .4f)))); draw_bulb(c, all[i]); } })); for (int i = 0; i < n; ++i) arcs.push_back(put(glow[0], i * a, 0));
  }
  void santa(const FxPlan& p) {
    constexpr float k = 1.08f; float W = p.mon.w / s, x = W * (p.santa_left ? .24f : .66f), y = (p.ground - p.mon.y) / s, bw = kSantaW * k, bh = kSantaH * k; Pt f{bw / 2 - 8 * k, bh - 4}; float left = x - f.x, top = y - f.y; put(sprite(bw, bh, [&](Canvas& c) { draw_santa(c, f, k); }), left, top);
    float r = 96 * k; Pt pin{r - 6, r - 6}; auto v = put(sprite(r + 24, r + 24, [&](Canvas& c) { draw_santa_arm(c, {pin.x - kShoulder.x * k, pin.y - (kShoulder.y - kFeet) * k}, k); }), left + f.x + kShoulder.x * k - pin.x, top + f.y + (kShoulder.y - kFeet) * k - pin.y);
    check_hresult(dev->CreateRotateTransform(arm.put())); arm->SetCenterX(pin.x * s); arm->SetCenterY(pin.y * s); v->SetTransform(arm.get());
  }
  void snow(const FxPlan& p) {
    float W = float(p.mon.w), H = float(p.mon.h); std::vector<Sprite> puff; for (int i = 0; i < kFlurries; ++i) puff.push_back(sprite(kFlurryW, kFlurryH, [&](Canvas& c) { for (int j = 0; j < (kind == 1 ? kInFlurry : 3); ++j) { Pt at{16 + dice() * (kFlurryW - 32), 16 + (j + dice() * .8f) * (kFlurryH - 32) / (kind == 1 ? kInFlurry : 3)}; if (kind == 2) { draw_fallen_petal(c, at, 6 + dice() * 5, dice() * 360, i + j); continue; } if (kind == 3) { float r = 1.2f + dice() * 1.1f; c.glow(at, r * 9, 0xE9FF8A78); c.circle(at, r, 0xFBFFD8FF); continue; } if (kind == 4) { int q = (i + j) % 3; if (q == 0) { float r = 6 + dice() * 5; c.circle(at, r, 0xFFFFFF30); c.ring(at, r, 0xFFFFFFC8, 1.3f); c.circle({at.x - r * .35f, at.y - r * .38f}, r * .22f, 0xFFFFFFE0); } else if (q == 1) { uint32_t col = kid_color(i * 3 + j); c.push(at, .9f + dice() * .4f); c.shape("M0 15Q5 24 0 33", 0, 0x6A7AB8A0, 1.2f); c.ellipse({0, 0}, 11, 14, with_alpha(col, .88f)); c.shape("M-3 17L0 12L3 17Z", col); c.push({-4, -5}, 1, 24); c.ellipse({0, 0}, 2.2f, 4.4f, 0xFFFFFF90); c.pop(); c.pop(); } else { c.push(at, .7f + dice() * .4f, dice() * 60 - 30); c.shape("M0 -11L3.2 -3.8L11 -3.2L5 1.9L7 9.5L0 5.3L-7 9.5L-5 1.9L-11 -3.2L-3.2 -3.8Z", 0xFFD04AF0); c.pop(); } continue; }
        if (kind == 5) { float r = 1.6f + dice() * 1.8f; uint32_t col = game_color((i + j) % 2); c.glow(at, r * 7, with_alpha(col, .5f)); c.push(at, 1, 45); c.fill({-r, -r, r * 2, r * 2}, 0, col); c.pop(); continue; } if (j == i) { draw_flake(c, at, i % 2 ? 10.f : 13.f, 12 + i * 14.f); continue; } float r = 1.4f + dice() * 2.4f; c.glow(at, r * 1.8f, 0xFFFFFFC0); c.circle(at, r, 0xFFFFFFFF); } }));
    int n = flurry_count(p.amount, W / s, H / s); if (kind != 1) n = std::max(3, n / 2); for (int i = 0; i < n; ++i) { float z = .62f + dice() * .5f; auto v = put(puff[i % kFlurries], 0, 0); v->SetTransform(D2D_MATRIX_3X2_F{z, 0, 0, z, 0, 0}); snowing.push_back({v, (i + dice()) * W / n - kFlurryW * z * s / 2, std::fmod(i * .618f + dice() * .2f, 1.f) * H, (kind == 3 ? 3 + dice() * 4 : kind == 4 ? 10 + dice() * 14 : kind == 5 ? 12 + dice() * 20 : 14 + z * 24 + dice() * 8) * s, kFlurryH * z * s, (kind == 1 ? 6 + dice() * 16 : 24 + dice() * 34) * s, .3f + dice() * .5f, dice() * 6.28f}); }
  }
  bool step(float t) {  // mută tot la locul din clipa t; fals: nu s-a schimbat nimic
    bool moved = !snowing.empty(); RECT r; GetClientRect(h, &r); for (auto& f : snowing) { f.v->SetOffsetX(f.x + f.swing * std::sin(f.rate * t + f.phase)); float y = fall_at(f.y, f.speed, t, float(r.bottom), f.size); f.v->SetOffsetY(kind > 3 ? float(r.bottom) - f.size - y : y); }  // baloanele și scânteile urcă
    if (int g = int(t * 3); !arcs.empty() && g != glow_at) { glow_at = g; moved = true; for (size_t i = 0; i < arcs.size(); ++i) arcs[i]->SetContent(glow[(g + i * 2) % kGlowSteps].face.get()); } if (float a = arm ? wave_at(t) : 0; a != arm_at) { arm_at = a; arm->SetAngle(a); moved = true; } return moved;
  }
  void go() {
    if (run.joinable()) return; ResetEvent(halt); run = std::thread([this] {
      HANDLE tick = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS), both[] = {halt, tick}; if (!tick) return; SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); bool quick = !snowing.empty() || arm;
      for (;;) { LARGE_INTEGER due; due.QuadPart = -int64_t(quick ? 10'000'000 / fps - 65'000 : 1'200'000); SetWaitableTimer(tick, &due, 0, nullptr, nullptr, FALSE); if (WaitForMultipleObjects(2, both, FALSE, INFINITE) == WAIT_OBJECT_0) break; if (quick) DwmFlush(); if (step(float((GetTickCount64() - born) % 86'400'000) / 1000.f)) dev->Commit(); }
      CloseHandle(tick); });
  }
  void rest() { if (!run.joinable()) return; SetEvent(halt); run.join(); }
};
Effects::Effects() = default; Effects::~Effects() = default;
HWND Effects::hwnd() const { return d_ ? d_->h : nullptr; }
void Effects::set(const FxPlan& p) {
  if (!p.show.any() || p.mon.w < 1 || p.mon.h < 1) { stop(); return; } if ((d_ && p == p_) || (failed_ && p == p_)) return; d_.reset(); p_ = p;
  try { d_ = std::make_unique<Stage>(p); if (!hidden_) { ShowWindow(d_->h, SW_SHOWNOACTIVATE); d_->go(); } up_ = false; level(); failed_ = false; } catch (...) { d_.reset(); failed_ = true; }  // fără efecte, dar programul merge mai departe
}
void Effects::hide(bool on) { if (hidden_ == on) return; hidden_ = on; if (!d_) return; if (on) d_->rest(); ShowWindow(d_->h, on ? SW_HIDE : SW_SHOWNOACTIVATE); if (!on) d_->go(); }
void Effects::stop() { d_.reset(); hidden_ = false; }
static bool is_desktop(HWND h) { wchar_t c[32]; return h && IsWindowVisible(h) && GetClassNameW(h, c, 32) && (!wcscmp(c, L"Progman") || !wcscmp(c, L"WorkerW")); }
void Effects::level() {
  if (!d_) return; constexpr UINT f = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE; HWND h = d_->h; bool up = up_ && is_desktop(GetForegroundWindow()); for (HWND q = GetWindow(h, GW_HWNDPREV); q && !up; q = GetWindow(q, GW_HWNDPREV)) up = is_desktop(q); up_ = up;
  if (!up) { SetWindowPos(h, HWND_NOTOPMOST, 0, 0, 0, 0, f); SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, f); return; }
  HWND last = nullptr; for (HWND q = GetTopWindow(nullptr); q && (GetWindowLongW(q, GWL_EXSTYLE) & WS_EX_TOPMOST); q = GetWindow(q, GW_HWNDNEXT)) last = q; if (last && last != h) SetWindowPos(h, last, 0, 0, 0, 0, f);  // desktopul adus în față: ultima dintre ferestrele „mereu sus”, deci sub bară și sub cifre
}
