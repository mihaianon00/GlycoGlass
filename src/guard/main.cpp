// SPDX-License-Identifier: GPL-3.0-only
// guard.exe: citește glicemia, decide alarmele, le arată și le face auzite. Nu depinde de app.exe.
#include "core/app_name.h"
#include "core/demo.h"
#include "core/restart_budget.h"
#include "core/runtime.h"
#include "core/safely.h"
#include "core/strings_ro.h"
#include "core/taskbar.h"
#include "guard/alarm_window.h"
#include "guard/engine.h"
#include "guard/help_send.h"
#include "guard/nightscout.h"
#include "guard/pipe_server.h"
#include "guard/secrets.h"
#include <objbase.h>
#include <atomic>
#include <mutex>
#include <thread>

static constexpr UINT kSnap = WM_APP + 1;
struct Shown { Snapshot s; Settings set; SoundResult snd; int64_t now; };
struct Guard {
  RunOptions opt; std::filesystem::path dir; Settings set; bool demo; int64_t start = utc_now_ms(); HWND ui = nullptr;
  std::mutex m; Engine engine; std::vector<Command> todo; bool resumed = false; HelpWatch help;
  HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr), ask = CreateEventW(nullptr, FALSE, FALSE, nullptr); std::atomic<bool> quit{false}; int64_t since = 0; std::string url;
  explicit Guard(RunOptions o) : opt(std::move(o)), dir(opt.dir), set(load_settings(dir)), demo(!opt.demo.empty()), engine(set, History(history_dir(opt)), nullptr) {}
  static std::filesystem::path history_dir(const RunOptions& o) {  // demo începe mereu de la zero și nu atinge istoricul adevărat
    if (o.demo.empty()) return o.dir / L"istoric";
    auto p = o.dir / L"istoric-demo"; std::error_code e; std::filesystem::remove_all(p, e); return p;
  }
  bool active() const { return demo || (set.setup_done && !set.ns_url.empty()); }

  void fetch_loop() {
    (void)winrt_init();
    while (WaitForSingleObject(ask, INFINITE) == WAIT_OBJECT_0 && !quit) {
      int64_t from; std::string u; { std::lock_guard l(m); from = since; u = url; }
      FetchResult r; if (demo) r = demo_fetch(opt.demo, start, from, utc_now_ms()); else if (!safely([&] { auto k = load_secret(); r = fetch(u, k.value_or(""), from); if (k) SecureZeroMemory(k->data(), k->size()); })) r = {FetchStatus::BadResponse};  // orice ar trimite serverul, paznicul rămâne pornit
      { std::lock_guard l(m); engine.finish_fetch(r, utc_now_ms()); } SetEvent(wake);
    }
  }
  static HRESULT winrt_init() { return CoInitializeEx(nullptr, COINIT_MULTITHREADED); }

  void brain_loop(PipeServer& pipe) {
    (void)winrt_init(); int64_t last = utc_now_ms(), sent = 0, app_check = last + 2000; std::string before; RestartBudget budget; bool gave_up = false, app_seen = false; Taskbar tray(demo ? 2 : 1); WindowsIcons icons(demo ? 2 : 1), dex(demo ? 2 : 1, dexmate_window, kDexMark); TaskbarWatch watch; int64_t tray_check = last;
    auto rescue = [&] { bool hid = tray.hidden_by_us() || icons.hidden_by_us() || dex.hidden_by_us(); HWND a = hid ? FindWindowW(kAppWindow, demo ? L"demo" : L"") : nullptr; if (watch.should_restore(hid, running(Part::App, opt), a && IsHungAppWindow(a))) { tray.restore(); icons.restore(); dex.restore(); if (!demo) plain_windows(); } };  // app.exe a căzut sau s-a blocat
    rescue();
    while (!quit) {
      int64_t now = utc_now_ms(); Shown v; bool on;
      {
        std::lock_guard l(m);
        if (resumed || now - last > 90'000 || now < last - 5'000) { resumed = false; engine.on_resume(now); }  // și ceasul care sare înseamnă trezire
        for (auto c : todo) { if (c.kind == Command::Quit) quit = true; else if (c.kind == Command::ReloadSettings) { set = load_settings(dir); engine.reload(set); } else engine.apply(c, now); } todo.clear();
        on = active(); if (on) { if (auto f = engine.begin_fetch(now)) { since = *f; url = set.ns_url; SetEvent(ask); } v.s = engine.step(now); }
        v.s.demo = demo; v.set = set;
      }
      { std::optional<int> fresh; if (!v.s.last24h.empty() && now - v.s.last24h.back().t_ms < 15 * 60'000) fresh = v.s.last24h.back().mgdl; if (auto act = help.step(v.s.alarm, fresh, v.set, now); act != HelpWatch::Act::None && !demo) std::thread([s = v.set, q = v.s, act, d = dir] { auto why = act == HelpWatch::Act::Send ? HelpWhy::NoAnswer : HelpWhy::Clear; safely([&] { auto t = utc_now_ms(); save_help(d, {t, why, send_help(s, q, why, t)}); }); }).detach(); }
      last = now; v.now = now; if (quit) break;
      auto* rule = rule_for(v.set.alarms, v.s.alarm.kind); v.snd = SoundResult::Playing;
      if (rule && rule->sound && !v.s.alarm.snoozed && v.s.alarm.stage >= 3 && !opt.silent) v.snd = play_alarm(v.s.alarm.kind, v.set.alarms.volume); else stop_alarm();
      auto msg = encode(v.s); if (msg != before || now - sent >= 10'000) { pipe.broadcast(msg); before = std::move(msg); sent = now; }
      bool busy = v.s.alarm.kind != AlarmKind::None || v.s.low; PostMessageW(ui, kSnap, 0, LPARAM(new Shown(std::move(v))));
      if (now >= tray_check) { tray_check = now + 4000; rescue(); }
      if (!opt.alone && now >= app_check) {
        app_check = now + 5000;
        if (running(Part::App, opt)) app_seen = true;
        else if (!gave_up) { if (!app_seen || budget.allow(now)) launch(Part::App, opt); else { gave_up = true; std::thread([] { MessageBoxW(nullptr, ro::kAppStops, kAppName, MB_ICONWARNING | MB_SETFOREGROUND | MB_TOPMOST); }).detach(); } app_seen = true; }
      }
      WaitForSingleObject(wake, busy ? 1000 : 5000);
    }
    for (int i = 0; i < 10 && (tray.hidden_by_us() || icons.hidden_by_us() || dex.hidden_by_us()) && running(Part::App, opt); ++i) Sleep(100); rescue();
    stop_alarm(); quit = true; SetEvent(ask); PostMessageW(ui, WM_CLOSE, 0, 0);
  }
  void command(Command c) { { std::lock_guard l(m); todo.push_back(c); } SetEvent(wake); }
};

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int) {
  auto opt = read_options(); if (!opt.demo.empty() && !is_demo_name(opt.demo)) return 2;
  HANDLE one = claim(Part::Guard, opt); if (!one) return 0;
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); SetProcessShutdownParameters(0x100, 0);
  Guard g(opt); AlarmWindow win([&](Command c) { g.command(c); });
  struct Ctx { Guard* g; AlarmWindow* w; } ctx{&g, &win};
  WNDCLASSW c{}; c.hInstance = hi; c.lpszClassName = L"DL-guard";
  c.lpfnWndProc = [](HWND h, UINT m, WPARAM w, LPARAM l) -> LRESULT {
    if (m == WM_NCCREATE) SetWindowLongPtrW(h, GWLP_USERDATA, LONG_PTR(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
    auto* x = reinterpret_cast<Ctx*>(GetWindowLongPtrW(h, GWLP_USERDATA));
    switch (m) {
      case kSnap: { std::unique_ptr<Shown> v(reinterpret_cast<Shown*>(l)); x->w->show(v->s, v->set, v->snd, v->now); if (x->w->edge_visible()) SetTimer(h, 1, 500, nullptr); else KillTimer(h, 1); return 0; }
      case WM_TIMER: x->w->pulse(); return 0;
      case WM_POWERBROADCAST: if (w == PBT_APMRESUMEAUTOMATIC || w == PBT_APMRESUMESUSPEND) { { std::lock_guard k(x->g->m); x->g->resumed = true; } SetEvent(x->g->wake); } return TRUE;
      case WM_CLOSE: DestroyWindow(h); return 0;
      case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
  };
  RegisterClassW(&c); g.ui = CreateWindowExW(0, c.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, hi, &ctx); auto pw = RegisterSuspendResumeNotification(g.ui, DEVICE_NOTIFY_WINDOW_HANDLE);
  {
    PipeServer pipe(pipe_for(opt), [&](Command k) { g.command(k); });
    std::thread net([&] { g.fetch_loop(); }), brain([&] { g.brain_loop(pipe); });
    MSG m; while (GetMessageW(&m, nullptr, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    g.quit = true; SetEvent(g.wake); SetEvent(g.ask); win.hide(); brain.join();
    if (WaitForSingleObject(net.native_handle(), 3000) != WAIT_OBJECT_0) { ExitProcess(0); } net.join();
  }
  if (pw) UnregisterSuspendResumeNotification(pw); CloseHandle(one); return 0;
}
