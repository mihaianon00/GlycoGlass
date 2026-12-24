// SPDX-License-Identifier: GPL-3.0-only
#include "guard/engine.h"
#include "core/trend.h"
#include <algorithm>
static constexpr int64_t kDay = 86'400'000;
Engine::Engine(Settings s, History h, Fetch f) : set_(std::move(s)), hist_(std::move(h)), fetch_(std::move(f)), alarm_(set_.alarms) {}

std::optional<int64_t> Engine::begin_fetch(int64_t now) {
  if (due_ > now + kMinute) due_ = now;  // ora a sărit înapoi: nu așteptăm până „mâine”
  if (busy_ || now < due_) return {};
  busy_ = true; drop_ = false; auto& m = hist_.recent(); int64_t since = now - kDay;
  return !full_ && !m.empty() ? std::max(since, std::min(m.back().t_ms, now) - 60 * kMinute) : since;
}
void Engine::finish_fetch(const FetchResult& r, int64_t now) {
  busy_ = false; if (drop_) { drop_ = false; return; }  // răspuns de la adresa veche
  source_ = r.status; from_ = r.from;
  if (has_data(r.status)) { int ahead = 0; for (auto& x : r.readings) ahead += x.t_ms > now + kFuture; doubt_ = !r.server_ms && ahead >= 2;  // mai multe valori „din viitor”: ceasul nostru e în urmă și nu avem după ce să-l îndreptăm
    if (r.mixed) { auto v = r.readings; auto& m = hist_.recent(); std::erase_if(v, [&](auto& x) { auto i = std::lower_bound(m.begin(), m.end(), x.t_ms - 45'000, [](auto& a, int64_t t) { return a.t_ms < t; }); return i != m.end() && i->t_ms <= x.t_ms + 45'000 && i->t_ms != x.t_ms && std::abs(i->mgdl - x.mgdl) <= 3; }); hist_.add(v, now); }  // aceeași măsurătoare, venită și pe celălalt drum
    else hist_.add(r.readings, now); fails_ = 0; full_ = false; due_ = now + 30'000; }
  else { static constexpr int wait[] = {5'000, 10'000, 20'000, 30'000}; due_ = now + wait[std::min(fails_++, 3)]; }
}
Snapshot Engine::step(int64_t now) {
  if (!started_) { started_ = true; due_ = now; alarm_.hold_no_data(now + kMinute); }
  if (fetch_) if (auto since = begin_fetch(now)) { auto r = fetch_(*since); finish_fetch(r, now); if (has_data(r.status)) set_extras(r.extras); }
  Snapshot s;
  for (auto& r : hist_.recent()) if (r.t_ms >= now - kDay && r.t_ms <= now + kFuture) s.last24h.push_back(r);  // valorile „din viitor” nu ascund valorile bune
  auto& h = s.last24h; int v = h.empty() ? 0 : h.back().mgdl;
  s.fresh = h.empty() || doubt_ ? Freshness::Stale : freshness(h.back().t_ms, now); if (doubt_) s.clock = ClockState::Doubt;
  if (s.fresh != Freshness::Stale) s.delta = delta5(h); if (s.fresh == Freshness::Fresh) s.predict = predict15(h, now);
  s.alarm = alarm_.tick(h, now, !doubt_); s.extras = extras_; s.source = source_; s.from = from_;
  bool low = s.alarm.kind == AlarmKind::Low || s.alarm.kind == AlarmKind::VeryLow;
  if (low && v < 70 && !helping_) { helping_ = true; done_at_ = 0; help_.start(now); }
  if (helping_) {
    auto w = help_.view(v, h.empty() ? 0 : h.back().t_ms, s.fresh == Freshness::Fresh, low, now);
    if (w.step == LowStep::Done && !done_at_) done_at_ = now;
    if ((w.step == LowStep::Done && now - done_at_ >= kMinute) || (w.step == LowStep::TakeCarbs && !low)) helping_ = false; else s.low = w;
  }
  return s;
}
void Engine::on_resume(int64_t now) { due_ = now; fails_ = 0; full_ = true; helping_ = false; alarm_.hold_no_data(now + kMinute); }
void Engine::clock_moved(int64_t by, int64_t now) { alarm_.clock_moved(by); help_.clock_moved(by); if (done_at_) done_at_ += by; due_ = now; fails_ = 0; full_ = true; }
void Engine::reload(Settings s) { if (s.ns_url != set_.ns_url || s.phone != set_.phone) { due_ = 0; full_ = true; drop_ = busy_; } set_ = std::move(s); alarm_.set_config(set_.alarms); }
void Engine::apply(Command c, int64_t now) { if (c.kind == Command::ForgetHistory) { hist_.clear(); full_ = true; due_ = 0; drop_ = busy_; return; }
  if (c.kind == Command::Snooze) alarm_.snooze(now);
  if (c.kind == Command::TookCarbs && helping_) { help_.took_carbs(now); done_at_ = 0; alarm_.snooze(now, 15); }
}
