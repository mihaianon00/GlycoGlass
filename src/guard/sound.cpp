// SPDX-License-Identifier: GPL-3.0-only
#include "guard/sound.h"
#include <windows.h>
#include <audioclient.h>
#include <audiopolicy.h>
#include <endpointvolume.h>
#include <mmdeviceapi.h>
#include <winrt/base.h>
#include <algorithm>
#include <cmath>
#include <mutex>
#include <numbers>
#include <thread>
using enum AlarmKind;
Tone tone_for(AlarmKind k) {
  switch (k) {
    case VeryLow: return {{{988, 140}, {0, 40}, {740, 140}, {0, 40}, {988, 140}, {0, 40}, {740, 260}}, 1600};
    case Low: return {{{784, 200}, {0, 60}, {587, 200}, {0, 60}, {440, 320}}, 3500};
    case FallingFast: return {{{880, 110}, {784, 110}, {698, 110}, {587, 240}}, 5000};
    case NoData: return {{{523, 160}, {0, 200}, {523, 160}}, 8000};
    case RisingFast: return {{{587, 110}, {698, 110}, {784, 110}, {880, 240}}, 8000};
    case High: return {{{523, 220}, {0, 60}, {659, 320}}, 8000};
    case VeryHigh: return {{{523, 180}, {0, 50}, {659, 180}, {0, 50}, {831, 320}}, 5000};
    default: return {{}, 0};
  }
}
std::vector<float> render_tone(const Tone& t, float vol, int rate) {
  std::vector<float> r; const double pi2 = 2 * std::numbers::pi;
  for (auto& n : t.notes) {
    int c = rate * n.ms / 1000, edge = std::max(1, rate / 100);
    for (int i = 0; i < c; ++i) {
      double x = double(i) / rate, env = std::min({1.0, double(i) / edge, double(c - 1 - i) / edge});
      double v = n.hz <= 0 ? 0 : .72 * std::sin(pi2 * n.hz * x) + .2 * std::sin(2 * pi2 * n.hz * x) + .08 * std::sin(3 * pi2 * n.hz * x);
      r.push_back(float(v * env * vol));
    }
  }
  return r;
}
namespace {
constexpr int kRate = 48000;
winrt::com_ptr<IMMDevice> speaker() {
  winrt::com_ptr<IMMDeviceEnumerator> e; winrt::com_ptr<IMMDevice> d;
  if (SUCCEEDED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(e.put())))) e->GetDefaultAudioEndpoint(eRender, eConsole, d.put());
  return d;
}
SoundResult state() {
  auto d = speaker(); if (!d) return SoundResult::NoDevice;
  winrt::com_ptr<IAudioEndpointVolume> v; BOOL mute = FALSE; float level = 1;
  if (SUCCEEDED(d->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, nullptr, v.put_void()))) { v->GetMute(&mute); v->GetMasterVolumeLevelScalar(&level); }
  return mute || level < .01f ? SoundResult::Muted : SoundResult::Playing;
}
struct Com { bool ok = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); ~Com() { if (ok) CoUninitialize(); } };

struct Player {
  std::mutex m; std::thread t; HANDLE stop = CreateEventW(nullptr, TRUE, FALSE, nullptr); AlarmKind kind = None; float vol = 0; bool loop = false;
  ~Player() { halt(); }
  void halt() { if (t.joinable()) { SetEvent(stop); t.join(); } ResetEvent(stop); kind = None; }
  bool rest(DWORD ms) const { return WaitForSingleObject(stop, ms) == WAIT_OBJECT_0; }
  // false = dispozitivul a dispărut (căști scoase); se încearcă din nou cu cel nou
  bool play(const std::vector<float>& s, int period_ms) {
    auto d = speaker(); if (!d) return false;
    winrt::com_ptr<IAudioClient2> c; if (FAILED(d->Activate(__uuidof(IAudioClient2), CLSCTX_ALL, nullptr, c.put_void()))) return false;
    AudioClientProperties p{sizeof p, FALSE, AudioCategory_Alerts, AUDCLNT_STREAMOPTIONS_NONE}; c->SetClientProperties(&p);
    WAVEFORMATEX f{WAVE_FORMAT_IEEE_FLOAT, 1, kRate, kRate * 4, 4, 32, 0};
    if (FAILED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 2'000'000, 0, &f, nullptr))) return false;
    winrt::com_ptr<IAudioRenderClient> r; UINT32 size = 0; if (FAILED(c->GetService(IID_PPV_ARGS(r.put()))) || FAILED(c->GetBufferSize(&size)) || FAILED(c->Start())) return false;
    size_t total = loop ? std::max(s.size(), size_t(period_ms) * kRate / 1000) : s.size() + size, i = 0;
    while (!rest(50)) {
      UINT32 pad = 0; if (FAILED(c->GetCurrentPadding(&pad))) return false;
      UINT32 n = size - pad; BYTE* b; if (!n) continue; if (FAILED(r->GetBuffer(n, &b))) return false;
      auto* o = reinterpret_cast<float*>(b);
      for (UINT32 k = 0; k < n; ++k) { o[k] = i < s.size() ? s[i] : 0.f; if (++i >= total) { if (loop) i = 0; else i = total; } }
      r->ReleaseBuffer(n, 0); if (!loop && i >= total) break;
    }
    c->Stop(); return true;
  }
  void run(AlarmKind k, float v, bool again) {
    halt(); kind = k; vol = v; loop = again;
    t = std::thread([this, tone = tone_for(k), v] { Com com; auto s = render_tone(tone, v, kRate); while (!play(s, tone.repeat_ms)) if (!loop || rest(2000)) break; });
  }
};
Player& player() { static Player p; return p; }
SoundResult go(AlarmKind k, float v, bool loop) {
  Com com; auto& p = player(); std::lock_guard l(p.m); auto s = state();
  if (!loop || !p.loop || p.kind != k || p.vol != v) p.run(k, v, loop);
  return s;
}
}  // namespace
SoundResult play_alarm(AlarmKind k, float v) { return go(k, v, true); }
SoundResult play_once(AlarmKind k, float v) { return go(k, v, false); }
void stop_alarm() { auto& p = player(); std::lock_guard l(p.m); if (p.kind != None) p.halt(); }
