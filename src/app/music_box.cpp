// SPDX-License-Identifier: GPL-3.0-only
#include "app/music_box.h"
#include <windows.h>
#include <audioclient.h>
#include <mmdeviceapi.h>
#include <winrt/base.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <thread>
static constexpr float kBeat = .62f, kVerse = 36, kLast = 2 * kVerse; static constexpr int kRate = 24000;
const std::vector<SongNote>& song_notes() {
  static const auto all = [] {
    struct M { float b; int m; }; static constexpr M a[] = {{0, 77}, {.75f, 77}, {1, 77}, {2.5f, 79}, {3, 81}, {3.75f, 81}, {4, 81}, {5.5f, 81}, {6, 79}, {6.5f, 81}, {7, 82}, {8, 76}, {9, 79}, {10, 77}},
      b[] = {{-.5f, 84}, {0, 84}, {.5f, 81}, {1, 86}, {2.5f, 84}, {3, 84}, {3.75f, 82}, {4, 82}, {5.5f, 82}, {6, 82}, {6.5f, 79}, {7, 84}, {8.5f, 82}, {9, 82}, {9.75f, 81}, {10, 81}};
    static constexpr int F[] = {53, 65, 69, 72}, G[] = {55, 62, 67, 70}, C[] = {48, 64, 67, 70}; std::vector<SongNote> v;
    for (int s = 0; s < 2; ++s) {
      float o = 1 + s * kVerse; for (float t : {0.f, 24.f}) { v.push_back({o + t - .5f, 72, .8f}); for (auto& n : a) v.push_back({o + t + n.b, n.m, 1}); } for (auto& n : b) v.push_back({o + 12 + n.b, n.m, 1});
      const int* bars[] = {F, F, C, C, F, G, C, F, F, F, C, C}; for (int i = 0; i < 12; ++i) { auto* c = bars[i]; float t = o + i * 3; bool home = i == 3 || i == 11; auto low = [&](float x, const int* k, int j, float l) { v.push_back({t + x, k[j], l}); }; low(0, c, 0, .5f); if (home) { low(1, F, 0, .45f); low(1, F, 2, .3f); if (s) low(1.5f, F, 3, .25f); continue; } if (!s) { low(1, c, 1, .3f); low(1, c, 2, .3f); low(2, c, 2, .3f); low(2, c, 3, .3f); } else for (int k = 1; k < 6; ++k) low(k * .5f, c, k < 4 ? k : 6 - k, .3f); }
    }
    for (int i = 0; auto m : {65, 69, 72, 77, 81, 89}) v.push_back({1 + kLast + .5f + .16f * float(i++), m, .5f}); std::stable_sort(v.begin(), v.end(), [](auto& x, auto& y) { return x.beat < y.beat; }); return v; }();
  return all;
}
MusicBoxVoice::MusicBoxVoice(int rate) : rate_(rate), end_(int64_t((song_notes().back().beat * kBeat + 2.6f) * rate)) {}
float MusicBoxVoice::part() const { return float(double(at_) / double(end_)); } bool MusicBoxVoice::done() const { return at_ >= end_; } void MusicBoxVoice::restart() { at_ = 0; next_ = 0; rings_.clear(); }
void MusicBoxVoice::render(float* out, int n, float vol) {
  auto& s = song_notes(); static constexpr struct { float mul, loud, life; } tine[] = {{1, 1, 1.5f}, {2, .22f, .8f}, {4.07f, .16f, .3f}, {6.3f, .07f, .1f}};  // o lamelă de cutie muzicală: clinchet scurt, apoi ton curat
  for (int i = 0; i < n; ++i, ++at_) {
    while (next_ < s.size() && int64_t(s[next_].beat * kBeat * rate_) <= at_) { auto& k = s[next_++]; float hz = 440 * std::exp2((k.midi - 69) / 12.f); for (auto& t : tine) { float w = 6.2831853f * hz * t.mul / rate_; if (w > 2.9f) continue; float life = t.life * std::sqrt(520 / hz); rings_.push_back({0, -std::sin(w) * k.loud * t.loud, 2 * std::cos(w), std::exp(-1 / (life * rate_))}); } }
    float x = 0; for (auto& r : rings_) { float y = r.k * r.a - r.b; r.b = r.a * r.fade; r.a = y * r.fade; x += r.a; } if ((at_ & 511) == 0) std::erase_if(rings_, [](auto& r) { return std::fabs(r.a) + std::fabs(r.b) < 2e-4f; });
    float gone = std::min(1.f, float(end_ - at_) / (rate_ * 1.2f)); out[i] = at_ >= end_ ? 0 : x * .22f * vol * std::max(0.f, gone); }
}
struct MusicBoxPlayer::Work {
  std::mutex m; std::thread t; HANDLE halt = CreateEventW(nullptr, TRUE, FALSE, nullptr); std::atomic<bool> on = false; std::atomic<float> vol = .35f; std::atomic<int> part = 0; int left = 1; std::unique_ptr<SongVoice> v; explicit Work(Tune k) { if (k == Tune::Garden) v = std::make_unique<GardenVoice>(kRate); else v = std::make_unique<MusicBoxVoice>(kRate); } bool again() { if (left == 1) return false; if (left > 1) --left; v->restart(); return true; }  // left: 0 = mereu
  ~Work() { end(); CloseHandle(halt); } void end() { if (t.joinable()) { SetEvent(halt); t.join(); } ResetEvent(halt); on = false; }
  void play() {
    using winrt::com_ptr; com_ptr<IMMDeviceEnumerator> e; com_ptr<IMMDevice> d; com_ptr<IAudioClient2> c; if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(e.put()))) || FAILED(e->GetDefaultAudioEndpoint(eRender, eMultimedia, d.put())) || FAILED(d->Activate(__uuidof(IAudioClient2), CLSCTX_ALL, nullptr, c.put_void()))) return;
    AudioClientProperties p{sizeof p, FALSE, AudioCategory_Media, AUDCLNT_STREAMOPTIONS_NONE}; c->SetClientProperties(&p); WAVEFORMATEX f{WAVE_FORMAT_IEEE_FLOAT, 1, kRate, kRate * 4, 4, 32, 0}; if (FAILED(c->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM | AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY, 3'000'000, 0, &f, nullptr))) return;
    com_ptr<IAudioRenderClient> r; UINT32 size = 0; if (FAILED(c->GetService(IID_PPV_ARGS(r.put()))) || FAILED(c->GetBufferSize(&size)) || FAILED(c->Start())) return;
    while (WaitForSingleObject(halt, 100) != WAIT_OBJECT_0 && (!v->done() || again())) { UINT32 pad = 0; BYTE* b; if (FAILED(c->GetCurrentPadding(&pad))) break; UINT32 n = size - pad; if (!n) continue; if (FAILED(r->GetBuffer(n, &b))) break; v->render(reinterpret_cast<float*>(b), int(n), vol); r->ReleaseBuffer(n, 0); part = std::clamp(int(v->part() * 1000), 0, 1000); }
    c->Stop();
  }
};
MusicBoxPlayer::MusicBoxPlayer() = default; MusicBoxPlayer::~MusicBoxPlayer() = default;
bool MusicBoxPlayer::playing() const { return w_ && w_->on; } int MusicBoxPlayer::part() const { return w_ ? w_->part.load() : 0; } void MusicBoxPlayer::volume(float v) { if (w_) w_->vol = std::clamp(v, 0.f, 1.f); }
void MusicBoxPlayer::stop() { w_.reset(); } void MusicBoxPlayer::tune(Tune k) { if (k == tune_) return; tune_ = k; w_.reset(); }
void MusicBoxPlayer::toggle(float v, int times) {
  if (playing()) { w_->end(); return; } if (!w_) w_ = std::make_unique<Work>(tune_); w_->end(); if (w_->v->done()) { w_->v->restart(); w_->part = 0; } w_->vol = std::clamp(v, 0.f, 1.f); w_->left = times; w_->on = true;
  w_->t = std::thread([w = w_.get()] { bool com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); w->play(); if (w->v->done()) w->part = 0; if (com) CoUninitialize(); w->on = false; });
}
