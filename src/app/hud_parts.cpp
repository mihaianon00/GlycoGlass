// SPDX-License-Identifier: GPL-3.0-only
#include "app/hud_parts.h"
#include <dcomp.h>
#include <dwmapi.h>
#include <winrt/base.h>
#include <cmath>
#include <utility>
using winrt::check_hresult; using winrt::com_ptr; static constexpr UINT kStill = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE; static constexpr float kHalf = 98;
struct HudParts::Stage {
  HWND h = nullptr; com_ptr<IDCompositionDevice> dev; com_ptr<IDCompositionTarget> to; com_ptr<IDCompositionVisual> v; com_ptr<IDCompositionRotateTransform> rot; com_ptr<IUnknown> face; Layered art; int side; std::string theme; float angle = 0;
  Stage(int px, float k, const Theme& t) : side(px), theme(t.id) {
    static ATOM a = [] { WNDCLASSW c{}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"DL-cununa"; return RegisterClassW(&c); }(); (void)a;
    h = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"DL-cununa", L"Cununa", WS_POPUP, 0, 0, px, px, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr); if (!h) winrt::throw_last_error(); SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA);
    try {
      static auto make = reinterpret_cast<HRESULT(WINAPI*)(IUnknown*, REFIID, void**)>(reinterpret_cast<void*>(GetProcAddress(LoadLibraryExW(L"dcomp.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32), "DCompositionCreateDevice"))); if (!make) winrt::throw_hresult(E_NOTIMPL);
      check_hresult(make(nullptr, IID_PPV_ARGS(dev.put()))); check_hresult(dev->CreateTargetForHwnd(h, TRUE, to.put())); check_hresult(dev->CreateVisual(v.put())); check_hresult(to->SetRoot(v.get()));
      if (!art.create(L"", WS_EX_TRANSPARENT | WS_EX_NOACTIVATE, {0, 0, px, px}, nullptr)) winrt::throw_last_error(); BOOL on = TRUE; check_hresult(DwmSetWindowAttribute(art.hwnd(), DWMWA_CLOAK, &on, sizeof on)); { Canvas c(px, px, 1, L"Segoe UI"); draw_ornament(c, {px / 2.f, px / 2.f}, k, hud_style(t)); art.present(c, {0, 0}); } art.show(true); check_hresult(dev->CreateSurfaceFromHwnd(art.hwnd(), face.put()));
      check_hresult(v->SetContent(face.get())); v->SetBitmapInterpolationMode(DCOMPOSITION_BITMAP_INTERPOLATION_MODE_LINEAR); check_hresult(dev->CreateRotateTransform(rot.put())); rot->SetCenterX(px / 2.f); rot->SetCenterY(px / 2.f); check_hresult(v->SetTransform(rot.get())); check_hresult(dev->Commit());
    } catch (...) { DestroyWindow(h); throw; }
  }
  ~Stage() { rot = nullptr; v = nullptr; to = nullptr; face = nullptr; dev = nullptr; DestroyWindow(h); }
};
HudParts::HudParts() = default; HudParts::~HudParts() = default;
void HudParts::place(HWND main, Pt m, float k, const Theme& t) {
  int px = int(std::ceil(2 * kOrnament * k)); if ((!st_ && !failed_) || (st_ && (st_->side != px || st_->theme != t.id))) { float a = st_ ? st_->angle : 0; st_.reset(); try { st_ = std::make_unique<Stage>(px, k, t); st_->angle = a; failed_ = false; } catch (...) { failed_ = true; } }
  if (st_) { SetWindowPos(st_->h, nullptr, int(std::lround(m.x - px / 2.f)), int(std::lround(m.y - px / 2.f)), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); level(main); ShowWindow(st_->h, SW_SHOWNOACTIVATE); }
}
void HudParts::level(HWND main) {
  bool top = (GetWindowLongW(main, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0; if (st_) { SetWindowPos(st_->h, top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, kStill); SetWindowPos(st_->h, main, 0, 0, 0, 0, kStill); }
  if (HWND h = hot_.hwnd()) { SetWindowPos(h, top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0, kStill); HWND up = GetWindow(main, GW_HWNDPREV); if (up && up != h && !top) SetWindowPos(h, up, 0, 0, 0, 0, kStill); }
}
void HudParts::show(bool on) { if (st_) ShowWindow(st_->h, on ? SW_SHOWNOACTIVATE : SW_HIDE); if (!on) { on_ = false; hot_.destroy(); } }
void HudParts::hover(HWND main, Pt at, float k, size_t slot, const HudItem* i, const Theme& t) {
  if (!i) { on_ = false; hot_.destroy(); return; } bool fresh = !on_ || slot != slot_; item_ = *i; t_ = t; at_ = at; k_ = k; slot_ = slot; on_ = true; if (!hot_.hwnd()) hot_.create(L"", WS_EX_TRANSPARENT | WS_EX_NOACTIVATE, {0, 0, 8, 8}, nullptr); paint(); if (fresh) { hot_.show(true); level(main); }
}
void HudParts::paint() { int px = int(std::ceil(2 * kHalf * k_)); Canvas c(px, px, 1, t_.font); c.push({px / 2.f, px / 2.f}, k_); draw_hud_button(c, {0, 0}, item_, slot_, t_, true, turn_); c.pop(); hot_.present(c, {int(std::lround(at_.x - px / 2.f)), int(std::lround(at_.y - px / 2.f))}); }
void HudParts::tick(float s) { turn_ = std::fmod(turn_ + s * 40, 360.f * 60); if (on_) paint(); if (st_) { st_->angle = std::fmod(st_->angle + s * 5, 360.f); st_->rot->SetAngle(st_->angle); st_->dev->Commit(); } }

void Veil::open(RectI m, uint32_t c, std::function<void()> shut, std::function<void(int)> digit) {
  close(); shut_ = std::move(shut); digit_ = std::move(digit); static ATOM a = [] { WNDCLASSW w{}; w.lpfnWndProc = proc; w.hInstance = GetModuleHandleW(nullptr); w.lpszClassName = L"DL-umbra"; w.hCursor = LoadCursorW(nullptr, IDC_ARROW); return RegisterClassW(&w); }(); (void)a; b_ = CreateSolidBrush(RGB(c >> 24, c >> 16 & 255, c >> 8 & 255));
  h_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"DL-umbra", L"GlycoGlass HUD", WS_POPUP, m.x, m.y, m.w, m.h, nullptr, nullptr, GetModuleHandleW(nullptr), this); if (!h_) return; SetLayeredWindowAttributes(h_, 0, BYTE(c & 255), LWA_ALPHA); ShowWindow(h_, SW_SHOW); SetForegroundWindow(h_);
}
void Veil::close() { if (HWND h = std::exchange(h_, nullptr)) { SetWindowLongPtrW(h, GWLP_USERDATA, 0); DestroyWindow(h); } if (b_) DeleteObject(std::exchange(b_, nullptr)); }
LRESULT CALLBACK Veil::proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams)); auto* v = reinterpret_cast<Veil*>(GetWindowLongPtrW(h, GWLP_USERDATA)); if (!v) return DefWindowProcW(h, m, w, l); auto shut = [&] { auto f = v->shut_; if (f) f(); return LRESULT(0); };
  switch (m) { case WM_ERASEBKGND: { RECT r; GetClientRect(h, &r); FillRect(HDC(w), &r, v->b_); return 1; } case WM_LBUTTONDOWN: case WM_RBUTTONDOWN: return shut(); case WM_CLOSE: return shut(); case WM_KEYDOWN: if (w == VK_ESCAPE) return shut(); if (w >= '1' && w <= '8') { auto f = v->digit_; if (f) f(int(w - '1')); return 0; } break; case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE) { DWORD p = 0; if (l) GetWindowThreadProcessId(HWND(l), &p); if (p != GetCurrentProcessId()) return shut(); } break; }
  return DefWindowProcW(h, m, w, l);
}
