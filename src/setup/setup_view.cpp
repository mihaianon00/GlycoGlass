// SPDX-License-Identifier: GPL-3.0-only
#include "setup/setup_view.h"
#include "app/backdrop.h"
#include "app/theme_view.h"
#include "core/safely.h"
#include "core/strings_ro.h"
#include "core/theme.h"
#include <objbase.h>
#include <thread>
void build_setup(Ui& u, SetupView& v) {
  auto soft = with_alpha(u.t.ink, .80f); auto& c = u.c; Pt m{kInstW / 2, 64}; RectF tile{m.x - 32, 32, 64, 64}; c.fill(tile, 16, 0x16B8A0FF); c.fill({tile.x, tile.y, tile.w, 32}, 16, 0xFFFFFF1C); c.stroke(tile, 16, 0xFFFFFF40, 1); c.arc(m, 18, .625f, .75f, 0xFFFFFFFF, 5); c.circle(m, 5.2f, 0xFFFFFFFF);
  auto head = [&](const wchar_t* a, const std::wstring& b) { u.text(a, {30, 108, kInstW - 60, 36}, 25, 700, 0, Align::Center); c.text(b, {70, 148, kInstW - 140, 66}, {14.5f, soft, 500, Align::Center, Align::Left, false, true}); }; auto line = [&](float y) { c.line({0, y}, {kInstW, y}, with_alpha(u.t.ink, .14f), 1); }; line(396);
  auto two = [&](const wchar_t* a, std::function<void()> f, const wchar_t* b, std::function<void()> g) { if (a) u.button({30, 414, 130, 36}, a, false, std::move(f)); u.button({kInstW - 30 - 170, 414, 170, 36}, b, true, std::move(g)); };
  if (v.language && (v.step == SetupView::Ask || v.step == SetupView::RemoveAsk)) language_switch(u, {kInstW - 24 - 170, 24, 170, 30}, v.language);
  switch (v.step) {
    case SetupView::Ask: { head(v.update ? ro::kSetupUpdate : ro::kSetupTitle, v.update ? ro::kSetupUpdateSub : ro::kSetupSub); RectF b{70, 212, kInstW - 140, 96}; c.fill(b, 14, with_alpha(u.t.ink, .10f)); c.stroke(b, 14, with_alpha(u.t.ink, .14f), 1); u.toggle({b.x + 18, b.y, b.w - 36, 48}, ro::kSetupDesktop, v.desktop, [&v](bool x) { v.desktop = x; v.refresh(); }); c.line({b.x + 18, b.y + 48}, {b.x + b.w - 18, b.y + 48}, with_alpha(u.t.ink, .12f), 1); u.toggle({b.x + 18, b.y + 48, b.w - 36, 48}, ro::kAutostartAsk, v.autostart, [&v](bool x) { v.autostart = x; v.refresh(); }); c.text(ro::kSetupNote, {70, 322, kInstW - 140, 62}, {13, soft, 500, Align::Center, Align::Left, false, true}); two(ro::kCancel, v.quit, v.update ? ro::kSetupUpdateGo : ro::kSetupGo, v.go); break; }
    case SetupView::RemoveAsk: { head(ro::kRemoveTitle, ro::kRemoveSub); RectF b{70, 222, kInstW - 140, 84}; c.fill(b, 14, with_alpha(u.t.ink, .10f)); c.stroke(b, 14, v.data ? u.t.high : with_alpha(u.t.ink, .14f), 1); u.toggle({b.x + 18, b.y + 4, b.w - 36, 42}, ro::kRemoveData, v.data, [&v](bool x) { v.data = x; v.refresh(); }); u.text(v.data ? ro::kRemoveDataYes : ro::kRemoveDataNo, {b.x + 18, b.y + 46, b.w - 36, 24}, 13, 500, v.data ? u.t.high : soft); two(ro::kCancel, v.quit, ro::kRemoveGo, v.go); break; }
    case SetupView::Removed: head(ro::kRemovedTitle, v.data ? ro::kRemovedAll : ro::kRemoved); two(nullptr, nullptr, ro::kCloseWord, v.quit); break;
    case SetupView::Busy: head(ro::kSetupBusy, ro::kSetupBusySub); break;
    case SetupView::CloseIt: head(ro::kSetupClose, ro::kCloseFirst); two(ro::kCancel, v.quit, ro::kSetupRetry, v.go); break;
    case SetupView::Failed: head(ro::kSetupFailed, v.why); two(ro::kCancel, v.quit, ro::kSetupRetry, v.go); break;
    case SetupView::Done: head(ro::kSetupDone, ro::kSetupDoneSub); c.text(v.where, {40, 330, kInstW - 80, 40}, {12.5f, with_alpha(u.t.ink, .66f), 500, Align::Center, Align::Left, false, true}); two(ro::kCloseWord, v.quit, ro::kSetupStart, v.start); break; }
}
int setup_window(SetupView& v, const wchar_t* title, std::function<SetupView::Step()> work) {
  (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); static constexpr UINT kEnd = WM_APP + 60; const DWORD ui = GetCurrentThreadId(); Panel panel; v.refresh = [&] { panel.refresh(); }; v.quit = [] { PostQuitMessage(0); };
  v.go = [&] { v.step = SetupView::Busy; panel.refresh(); std::thread([&work, ui] { SetupView::Step r = SetupView::Failed; safely([&] { (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); r = work(); }); PostThreadMessageW(ui, kEnd, r, 0); }).detach(); };
  auto a = work_area_at({0, 0}); float s = std::min({scale_at({0, 0}), a.w / (kInstW + 20), a.h / (kInstH + 20)}); RectI r{0, 0, int(kInstW * s), int(kInstH * s)}; r.x = a.x + (a.w - r.w) / 2; r.y = a.y + (a.h - r.h) / 2; auto bg = draw_backdrop("curent", r.w, r.h); for (auto& p : bg) { auto f = [&](int k, uint32_t to) { return ((p >> k & 255) * 34 + to * 66) / 100 << k; }; p = 0xFF000000 | f(16, 0x12) | f(8, 0x1E) | f(0, 0x2D); }
  panel.open(title, r, s, find_theme(""), std::move(bg), [&](Ui& u) { build_setup(u, v); }, [&] { if (v.step != SetupView::Busy) PostQuitMessage(0); }); MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { if (m.message == kEnd && !m.hwnd) { v.step = SetupView::Step(m.wParam); panel.refresh(); continue; } TranslateMessage(&m); DispatchMessageW(&m); } panel.close(); return v.step == SetupView::Done || v.step == SetupView::Removed ? 0 : 1;
}
