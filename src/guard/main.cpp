// SPDX-License-Identifier: GPL-3.0-only
// guard.exe: citește glicemia, decide alarmele, le arată și le face auzite. Nu depinde de app.exe.
#include "core/app_name.h"
#include "core/demo.h"
#include "core/restart_budget.h"
#include "core/runtime.h"
#include "core/safely.h"
#include "core/strings_ro.h"
#include "core/taskbar.h"
#include "core/true_clock.h"
#include "guard/alarm_window.h"
#include "guard/engine.h"
#include "guard/help_send.h"
#include "guard/nightscout.h"
#include "guard/phone.h"
#include "guard/two_ways.h"
#include "guard/pipe_server.h"
#include "guard/secrets.h"
#include <objbase.h>
#include <atomic>
#include <mutex>
#include <thread>

static constexpr UINT kSnap = WM_APP + 1;
struct Shown { Snapshot s; Settings set; SoundResult snd; int64_t now; };
static Snapshot made_up_low(int64_t now) {  // „Probează” din setări: cum arată și cum sună o alarmă gravă, cu valori inventate
  Snapshot s; for (int i = 12; i >= 0; --i) s.last24h.push_back({now - i * 5 * kMinute - 20'000, 48 + i * 9, Trend::SingleDown}); s.fresh = Freshness::Fresh; s.source = FetchStatus::Ok; s.delta = -9; s.demo = true; s.alarm = {AlarmKind::VeryLow, 3, now, false, 3}; s.low = LowView{}; s.low->urgent = true; return s;
}
struct Guard {
  RunOptions opt; std::filesystem::path dir; Settings set; bool demo; int64_t start = utc_now_ms(); HWND ui = nullptr;
  std::mutex m; Engine engine; std::vector<Command> todo; bool resumed = false; HelpWatch help; TrueClock clock;
  HANDLE wake = CreateEventW(nullptr, FALSE, FALSE, nullptr), ask = CreateEventW(nullptr, FALSE, FALSE, nullptr); std::atomic<bool> quit{false}; int64_t since = 0; std::string url; std::shared_ptr<std::atomic<int>> told = std::make_shared<std::atomic<int>>(0);  // ce s-a ales de ultimul mesaj de ajutor: 1 a ajuns, 2 nu
  explicit Guard(RunOptions o) : opt(std::move(o)), dir(opt.dir), set(load_settings(dir)), demo(!opt.demo.empty()), engine(set, History(history_dir(opt)), nullptr) {}
  static std::filesystem::path history_dir(const RunOptions& o) {  // demo începe mereu de la zero și nu atinge istoricul adevărat
    if (o.demo.empty()) return o.dir / L"istoric";
    auto p = o.dir / L"istoric-demo"; std::error_code e; std::filesystem::remove_all(p, e); return p;
  }
  bool active() const { return demo || (set.setup_done && (!set.ns_url.empty() || set.phone.on)); }
  PhoneSettings phone; std::string found; uint64_t looked = 0; TwoWays ways;  // found: unde l-am găsit ultima dată
  FetchResult from_phone(int64_t from, const PhoneSettings& p) {
    auto k = load_secret(kPhoneSlot); auto key = k.value_or(""); FetchResult r; r.from = From::Phone;
    auto reach = [&](const std::string& a) { if (a.empty()) return false; r = fetch_phone(a, key, from, utc_now_ms(), 5'000); bool ok = r.status != FetchStatus::Offline && r.status != FetchStatus::BadResponse; if (ok) found = a; return ok; };
    if (!reach(p.address) && !(found != p.address && reach(found))) { const bool wide = !looked || GetTickCount64() - looked > 10 * 60'000; if (wide) looked = GetTickCount64(); if (auto f = find_phone(key, wide); !f.address.empty()) reach(f.address); }  // telefonul își poate schimba adresa: îl căutăm la ușa rețelei, iar prin casă cel mult o dată la 10 minute
    if (k) SecureZeroMemory(k->data(), k->size()); SecureZeroMemory(key.data(), key.size()); return r;
  }

  void fetch_loop() {
    (void)winrt_init();
    while (WaitForSingleObject(ask, INFINITE) == WAIT_OBJECT_0 && !quit) {
      int64_t from; std::string u; PhoneSettings p; { std::lock_guard l(m); from = since; u = url; p = phone; }
      FetchResult r; Way way; if (demo) r = demo_fetch(opt.demo, start, from, utc_now_ms()); else if (!safely([&] {
        auto site = [&] { auto k = load_secret(); auto q = fetch_glucose(u, k.value_or(""), from, 10'000, way); if (k) SecureZeroMemory(k->data(), k->size()); return q; };
        if (!p.on) { r = site(); return; } if (u.empty()) { r = from_phone(from, p); return; }
        r = ways.read(p.first, GetTickCount64(), [] { return utc_now_ms(); }, site, [&] { return from_phone(from, p); }); if (r.from == From::Phone) way = {};
      })) r = {FetchStatus::BadResponse};  // orice ar trimite serverul, paznicul rămâne pornit
      if (r.from == From::Phone) r.extras = ways.merged(r.extras);
      { std::lock_guard l(m); if (r.server_ms) { clock.heard(r.server_ms, r.server_tick); set_clock_off(clock.offset(laptop_now_ms(), GetTickCount64())); } engine.finish_fetch(r, utc_now_ms()); if (demo || (r.from == From::Phone && has_data(r.status))) engine.set_extras(r.extras); } SetEvent(wake);
      if (std::optional<Extras> e; way.open && safely([&] { e = fetch_extras(way, utc_now_ms(), 5'000); }) && e) { { std::lock_guard l(m); ways.site_extras(*e); if (u == url) engine.set_extras(*e); } SetEvent(wake); }  // alarma nu a așteptat după ele
      SecureZeroMemory(way.query.data(), way.query.size()); SecureZeroMemory(way.header.data(), way.header.size());
    }
  }
  static HRESULT winrt_init() { return CoInitializeEx(nullptr, COINIT_MULTITHREADED); }

  void brain_loop(PipeServer& pipe) {
    (void)winrt_init(); int64_t last = utc_now_ms(), sent = 0; uint64_t beat = GetTickCount64(); int64_t app_check = last + 2000; std::string before; RestartBudget budget; bool gave_up = false, app_seen = false, looping = false; int64_t chimed = 0, trying = 0; Command trial{Command::TryAlarm}; Taskbar tray(demo ? 2 : 1); WindowsIcons icons(demo ? 2 : 1), dex(demo ? 2 : 1, dexmate_window, kDexMark); TaskbarWatch watch; int64_t tray_check = last;
    auto rescue = [&] { bool hid = tray.hidden_by_us() || icons.hidden_by_us() || dex.hidden_by_us(); HWND a = hid ? FindWindowW(kAppWindow, demo ? L"demo" : L"") : nullptr; if (watch.should_restore(hid, running(Part::App, opt), a && IsHungAppWindow(a))) { tray.restore(); icons.restore(); dex.restore(); if (!demo) plain_windows(); } };  // app.exe a căzut sau s-a blocat
    rescue();
    while (!quit) {
      Shown v; bool on; int64_t now; const uint64_t tick = GetTickCount64();
      {
        std::lock_guard l(m); const int64_t off = clock.offset(laptop_now_ms(), tick); set_clock_off(off); now = utc_now_ms();
        const int64_t slept = int64_t(tick - beat), moved = now - last - slept; beat = tick;  // cronometrul merge și în somn, deci deosebim somnul de un ceas mutat
        if (resumed || slept > 90'000) { resumed = false; engine.on_resume(now); } else if (moved > 5'000 || moved < -5'000) engine.clock_moved(moved, now);
        for (auto c : todo) { if (c.kind == Command::Quit) quit = true; else if (c.kind == Command::ReloadSettings) { set = load_settings(dir); engine.reload(set); } else if (c.kind == Command::TryAlarm) { trying = now + 15'000; trial = c; } else if (trying > now) trying = 0; else engine.apply(c, now); } todo.clear();  // orice buton apăsat în timpul probei o închide
        on = active(); if (on) { if (auto f = engine.begin_fetch(now)) { since = *f; url = set.ns_url; phone = set.phone; SetEvent(ask); } v.s = engine.step(now); }
        v.s.demo = demo; v.set = set; v.s.clock_off = off; if (off && v.s.clock == ClockState::Good) v.s.clock = ClockState::Fixed;
      }
      if (int r = told->exchange(0)) help.answer(r == 1, int64_t(tick));
      if (auto act = help.step(help_sight(v.s, now), v.set, int64_t(tick)); act != HelpWatch::Act::None) { if (demo) help.answer(true, int64_t(tick)); else std::thread([s = v.set, q = v.s, act, d = dir, told = told] { auto why = act == HelpWatch::Act::Send ? HelpWhy::NoAnswer : HelpWhy::Clear; auto r = HelpResult::NoNet; safely([&] { auto t = utc_now_ms(); r = send_help(s, q, why, t); save_help(d, {t, why, r}); }); *told = r == HelpResult::Sent ? 1 : 2; }).detach(); }
      last = now; v.now = now; if (quit) break;
      auto msg = encode(v.s); if (msg != before || now - sent >= 10'000) { pipe.broadcast(msg); before = std::move(msg); sent = now; }
      if (v.s.alarm.kind != AlarmKind::None || v.s.low) trying = 0; else if (trying > now) { v.s = made_up_low(now); v.set.alarms.force = trial.force; v.set.alarms.volume = trial.volume; v.set.alarms.very_low.on = v.set.alarms.very_low.sound = true; }  // o alarmă adevărată are întâietate
      v.set.alarms = heard_with(v.set.alarms, v.s.from == From::Phone); auto look = look_of(v.s.alarm, v.set.alarms); v.snd = SoundResult::Playing; const float loud = look.full ? std::max(v.set.alarms.volume, .85f) : v.set.alarms.volume; const int64_t chime = v.s.alarm.since_ms + (now - v.s.alarm.since_ms) / (5 * kMinute) * 7 + int(v.s.alarm.kind);
      if (look.sound == 2 && !opt.silent) { v.snd = play_alarm(v.s.alarm.kind, loud); looping = true; } else { if (looping) stop_alarm(); looping = false; if (look.sound == 1 && !opt.silent && chime != chimed) { v.snd = play_once(v.s.alarm.kind, loud); chimed = chime; } }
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
