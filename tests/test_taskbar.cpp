// SPDX-License-Identifier: GPL-3.0-only
// Toate probele folosesc o fereastră falsă, nu bara Windows adevărată.
#include "check.h"
#include "core/taskbar.h"
struct Fake { HWND h; RectI work{0, 0, 1536, 912}; int sets = 0; bool told = false;
  Fake() { static ATOM a = [] { WNDCLASSW c{}; c.lpfnWndProc = DefWindowProcW; c.hInstance = GetModuleHandleW(nullptr); c.lpszClassName = L"DL-bara-falsa"; return RegisterClassW(&c); }(); (void)a; h = CreateWindowExW(WS_EX_TOOLWINDOW, L"DL-bara-falsa", L"", WS_POPUP, -9000, 0, 50, 50, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr); ShowWindow(h, SW_SHOWNOACTIVATE); }
  ~Fake() { DestroyWindow(h); } Taskbar bar(int owner = 1) { return Taskbar(owner, L"DL-bara-falsa", {[this] { return work; }, [this](RectI r, bool tell) { work = r; told = tell; ++sets; }}); }
  bool seen() { MSG m; while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m); return IsWindowVisible(h); } };
static const RectI kFull{0, 0, 1536, 960}, kFirst{0, 0, 1536, 912};
TEST(taskbar_hides_and_returns) { Fake f; auto t = f.bar(); CHECK(!t.hidden_by_us()); CHECK(t.hide(kFull)); CHECK(!f.seen()); CHECK(t.hidden_by_us()); CHECK(f.work == kFull); CHECK(!f.told); t.restore(); CHECK(f.seen()); CHECK(!t.hidden_by_us()); CHECK(f.work == kFirst); CHECK(f.told); }
TEST(taskbar_first_state_kept) { Fake f; auto t = f.bar(); t.hide(kFull); t.hide({0, 0, 1536, 880}); CHECK(f.work == RectI{0, 0, 1536, 880}); auto n = f.sets; t.hide({0, 0, 1536, 880}); CHECK(f.sets == n); f.bar().restore(); CHECK(f.work == kFirst); }
TEST(taskbar_another_process_can_restore) { Fake f; f.bar().hide(kFull); auto guard = f.bar(); CHECK(guard.hidden_by_us()); guard.restore(); CHECK(f.seen()); CHECK(f.work == kFirst); }
TEST(taskbar_demo_does_not_touch_real) { Fake f; f.bar(1).hide(kFull); auto demo = f.bar(2); CHECK(!demo.hidden_by_us()); demo.restore(); CHECK(!f.seen()); f.bar(1).restore(); CHECK(f.seen()); }
TEST(taskbar_peek) { Fake f; auto t = f.bar(); t.peek(true); CHECK(f.sets == 0); t.hide(kFull); t.peek(true); CHECK(f.seen()); CHECK(t.hidden_by_us()); t.peek(false); CHECK(!f.seen()); t.restore(); CHECK(f.seen()); }
TEST(taskbar_restore_without_hide_changes_nothing) { Fake f; ShowWindow(f.h, SW_HIDE); f.bar().restore(); CHECK(!f.seen()); CHECK(f.sets == 0); }
TEST(taskbar_missing_window) { Taskbar t(1, L"DL-nu-exista", {[] { return RectI{}; }, [](RectI, bool) {}}); CHECK(!t.hide(kFull)); CHECK(!t.hidden_by_us()); t.restore(); }
TEST(taskbar_guard_decides) { TaskbarWatch w; CHECK(!w.should_restore(false, false, false)); CHECK(w.should_restore(true, false, false)); CHECK(!w.should_restore(true, true, false)); CHECK(!w.should_restore(true, true, true)); CHECK(!w.should_restore(true, true, true)); CHECK(w.should_restore(true, true, true)); TaskbarWatch v; v.should_restore(true, true, true); v.should_restore(true, true, true); v.should_restore(true, true, false); CHECK(!v.should_restore(true, true, true)); }
TEST(taskbar_connect_does_not_bring_dexmate_back) { CHECK(SecondView::wish(true, false, true)); CHECK(SecondView::wish(true, true, true)); CHECK(!SecondView::wish(true, true, false)); CHECK(!SecondView::wish(false, false, true) && !SecondView::wish(false, true, true)); }  // apăsat „Conectare” cu programul deja configurat
TEST(taskbar_second_view_only_when_calm) { SecondView v{true, false, false, false, 60'000}; CHECK(v.hide()); for (auto f : {&SecondView::windows_mode, &SecondView::guard_lost, &SecondView::alarm}) { auto q = v; q.*f = true; CHECK(!q.hide()); } auto q = v; q.wanted = false; CHECK(!q.hide()); q = v; q.age_ms = 11 * 60'000; CHECK(!q.hide()); q.age_ms = -1; CHECK(!q.hide()); }  // date vechi, alarmă sau paznic lipsă: DexMate se vede din nou
