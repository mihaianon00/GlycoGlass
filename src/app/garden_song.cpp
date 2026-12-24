// SPDX-License-Identifier: GPL-3.0-only
#include "app/music_box.h"
#include <algorithm>
#include <cmath>
// Melodia temei Flori, compusă de noi: lentă, joasă, cu un fond cald sub sunete de harpă și un ecou ușor. Acordată la 432 Hz, puțin mai jos ca de obicei; e o alegere de gust, nu un tratament.
static constexpr float kBeatG = .98f, kTau = 6.2831853f; static constexpr int kBars = 16;
const std::vector<SongNote>& garden_notes() {  // beat: în timpi, patru pe măsură
  static const auto all = [] {
    struct M { float b; int m; float l; }; static constexpr M tune[] = {{0, 69, .9f}, {1.5f, 72, .8f}, {2, 74, .85f}, {3, 72, .7f}, {4, 69, .85f}, {5.5f, 67, .7f}, {6, 65, .8f}, {8, 74, .9f}, {9.5f, 77, .75f}, {10, 74, .8f}, {11, 72, .7f}, {12, 67, .8f}, {13, 69, .7f}, {14, 67, .75f},
      {16, 72, .9f}, {17.5f, 74, .75f}, {18, 76, .85f}, {19, 74, .7f}, {20, 72, .8f}, {21.5f, 69, .7f}, {22, 72, .75f}, {24, 70, .85f}, {25, 69, .7f}, {26, 67, .75f}, {27, 65, .65f}, {28, 67, .8f}, {29.5f, 69, .7f}, {30, 65, .8f}};
    static constexpr int chord[8][4] = {{41, 53, 57, 60}, {38, 53, 57, 60}, {34, 50, 53, 57}, {36, 52, 55, 60}, {45, 52, 55, 60}, {38, 53, 57, 60}, {43, 50, 53, 58}, {41, 53, 57, 60}}; std::vector<SongNote> v;
    for (int bar = 0; bar < kBars; ++bar) { auto* c = chord[bar % 8]; float t = float(bar) * 4; v.push_back({t, c[0] + 12, .42f}); static constexpr int up[] = {1, 2, 3, 2, 3, 2, 1}; for (int k = 0; k < 7; ++k) v.push_back({t + .5f + float(k) * .5f, c[up[k]] + (bar >= 8 && k % 3 == 2 ? 12 : 0), .20f + (k % 2 ? 0 : .04f)}); }
    for (auto& n : tune) { v.push_back({n.b, n.m, n.l}); bool fill = std::fmod(n.b, 2.f) == 0; v.push_back({32 + n.b, n.m, n.l * .9f}); if (fill) v.push_back({32 + n.b + .03f, n.m - (n.m % 12 == 7 ? 5 : n.m % 12 == 5 || n.m % 12 == 0 || n.m % 12 == 10 ? 8 : 9), n.l * .32f}); }
    for (int i = 0; auto m : {65, 69, 72, 76, 81}) v.push_back({64 + .22f * float(i++), m, .5f - .05f * float(i)}); std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.beat < b.beat; }); return v; }();
  return all;
}
static float pitch(float midi) { return 432 * std::exp2((midi - 69) / 12); }
GardenVoice::GardenVoice(int rate) : rate_(rate), end_(int64_t((garden_notes().back().beat * kBeatG + 6) * rate)) { static constexpr float ms[] = {61.3f, 73.7f, 89.1f, 13.7f}; for (int i = 0; i < 4; ++i) echo_[i].line.assign(size_t(ms[i] * rate / 1000), 0.f); }
float GardenVoice::part() const { return float(double(at_) / double(end_)); } bool GardenVoice::done() const { return at_ >= end_; }
void GardenVoice::restart() { at_ = 0; next_ = 0; strings_.clear(); for (auto& e : echo_) { std::fill(e.line.begin(), e.line.end(), 0.f); e.at = 0; e.low = 0; } }
void GardenVoice::render(float* out, int n, float vol) {
  auto& s = garden_notes(); static constexpr struct { float mul, loud, life; } tone[] = {{1, 1, 2.6f}, {2, .34f, 1.5f}, {3, .10f, .8f}, {4.02f, .04f, .35f}};  // harpă: moale la început, lungă la sfârșit
  static constexpr int pad[8][3] = {{53, 57, 64}, {50, 57, 65}, {50, 58, 65}, {48, 55, 64}, {52, 57, 64}, {50, 57, 65}, {50, 55, 65}, {53, 57, 60}};
  for (int i = 0; i < n; ++i, ++at_) {
    while (next_ < s.size() && int64_t(s[next_].beat * kBeatG * rate_) <= at_) { auto& k = s[next_++]; float hz = pitch(float(k.midi)); for (auto& t : tone) { float w = kTau * hz * t.mul / rate_; if (w > 2.6f) continue; strings_.push_back({w, 0, k.loud * t.loud, std::exp(-1 / (t.life * std::sqrt(330 / hz) * rate_)), 0}); } }
    const float soft = 1.f / (.012f * rate_); float x = 0; for (auto& r : strings_) { r.at += r.step; if (r.at > kTau) r.at -= kTau; r.in = std::min(1.f, r.in + soft); r.loud *= r.fade; x += std::sin(r.at) * r.loud * r.in; } if ((at_ & 511) == 0) std::erase_if(strings_, [](auto& r) { return r.loud < 3e-4f; });
    double sec = double(at_) / rate_, bar = 4 * kBeatG; int b = int(sec / bar); float u = float(sec / bar - b), y = 0; if (b <= kBars) { auto breath = [&](int k, float gain) { if (k < 0 || k >= kBars) return; for (int j = 0; j < 3; ++j) { double f = pitch(float(pad[k % 8][j])); y += gain * float(std::sin(kTau * std::fmod(f * sec, 1.)) + .55 * std::sin(kTau * std::fmod(f * 1.0035 * sec, 1.)) + .12 * std::sin(kTau * std::fmod(f * 2 * sec, 1.))); } }; float in = std::min(1.f, u / .45f); in = in * in * (3 - 2 * in); breath(b, in); breath(b - 1, 1 - in); }  // fiecare acord intră peste cel de dinainte
    float dry = x * .17f + y * .040f, wet = 0; for (int j = 0; j < 3; ++j) { auto& e = echo_[j]; float q = e.line[e.at]; e.low += (q - e.low) * .42f; e.line[e.at] = dry + e.low * .76f; if (++e.at == e.line.size()) e.at = 0; wet += q; } { auto& e = echo_[3]; float q = e.line[e.at], z = wet / 3 + q * .5f; e.line[e.at] = z; if (++e.at == e.line.size()) e.at = 0; wet = q - z * .5f; }
    float gone = std::clamp(float(end_ - at_) / (rate_ * 3.f), 0.f, 1.f), come = std::min(1.f, float(at_) / (rate_ * .8f)); out[i] = at_ >= end_ ? 0 : (dry + wet * .42f) * 1.35f * vol * gone * come; }
}
