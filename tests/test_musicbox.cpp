// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "app/music_box.h"
#include <windows.h>
#include <mmsystem.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
static std::vector<float> whole(int rate, float vol) { MusicBoxVoice v(rate); std::vector<float> a; float b[480]; while (!v.done()) { v.render(b, 480, vol); a.insert(a.end(), b, b + 480); } return a; }
static double power(const std::vector<float>& v, size_t at, size_t n, double hz, int rate) { double w = 6.283185307 * hz / rate, re = 0, im = 0; for (size_t i = 0; i < n && at + i < v.size(); ++i) { re += v[at + i] * std::cos(w * double(i)); im += v[at + i] * std::sin(w * double(i)); } return std::sqrt(re * re + im * im) / double(n); }
TEST(musicbox_notes_in_order) { auto& n = song_notes(); CHECK(n.size() > 150); CHECK(std::is_sorted(n.begin(), n.end(), [](auto& a, auto& b) { return a.beat < b.beat; })); for (auto& x : n) CHECK(x.beat >= 0 && x.midi >= 48 && x.midi <= 96 && x.loud > 0 && x.loud <= 1); }
TEST(musicbox_sound_is_clean) {
  auto a = whole(24000, 1); double s = a.size() / 24000.; CHECK(s > 35 && s < 65); float top = 0; for (auto x : a) { CHECK(std::isfinite(x)); top = std::max(top, std::fabs(x)); if (!std::isfinite(x)) break; } printf("  %.0f s, varf %.2f\n", s, top); CHECK(top > .15f && top < .98f); float end = 0; for (size_t i = a.size() - 600; i < a.size(); ++i) end = std::max(end, std::fabs(a[i])); CHECK(end < .01f); }
TEST(musicbox_plays_the_right_notes) {  // începutul: do, fa, fa, fa, sol, la
  auto a = whole(24000, 1); auto at = [](double beat) { return size_t(beat * .62 * 24000) + 300; }; auto hz = [](int m) { return 440 * std::exp2((m - 69) / 12.); };
  for (auto [beat, m] : {std::pair{.5, 72}, {1., 77}, {2., 77}, {3.5, 79}, {4., 81}, {8., 82}, {9., 76}}) { double me = power(a, at(beat), 3000, hz(m), 24000); for (int o : {-1, 1}) CHECK(me > 2 * power(a, at(beat), 3000, hz(m + o), 24000)); } }
TEST(musicbox_volume_zero_is_silent) { auto a = whole(8000, 0); CHECK(std::all_of(a.begin(), a.end(), [](float x) { return x == 0; })); }
TEST(musicbox_quiet_until_asked) { MusicBoxPlayer p; CHECK(!p.playing()); CHECK(p.part() == 0); p.stop(); CHECK(!p.playing()); }
TEST(musicbox_play_pause_stop) { if (!waveOutGetNumDevs()) { MusicBoxPlayer q; q.toggle(0); q.stop(); CHECK(!q.playing()); return; }  // un calculator fără boxe nu are ce cânta
  MusicBoxPlayer p; p.toggle(0); CHECK(p.playing()); Sleep(450); int at = p.part(); p.toggle(0); CHECK(!p.playing()); CHECK(p.part() == at || p.part() >= at); p.toggle(0); p.stop(); CHECK(!p.playing()); CHECK(p.part() == 0); }
TEST(musicbox_cost) { auto t = GetTickCount64(); auto a = whole(24000, 1); auto ms = double(GetTickCount64() - t); printf("  %.0f ms pentru %.0f s de muzica\n", ms, a.size() / 24000.); CHECK(ms < a.size() / 24. * .2); wchar_t d[300]; if (GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) { std::ofstream f(std::filesystem::path(d) / "brad.wav", std::ios::binary); uint32_t n = uint32_t(a.size() * 2), r = 24000, h[] = {0x46464952, 36 + n, 0x45564157, 0x20746D66, 16, 1 | 1 << 16, r, r * 2, 2 | 16 << 16, 0x61746164, n}; f.write(reinterpret_cast<char*>(h), sizeof h); for (auto x : a) { short q = short(x * 32000); f.write(reinterpret_cast<char*>(&q), 2); } } }
TEST(musicbox_garden_song_is_calm) {  // fără vârfuri, fără început brusc și se termină în liniște
  GardenVoice v(24000); std::vector<float> a; float b[480]; while (!v.done()) { v.render(b, 480, 1); a.insert(a.end(), b, b + 480); } float peak = 0, first = 0; double sum = 0; for (size_t i = 0; i < a.size(); ++i) { CHECK(std::isfinite(a[i])); peak = std::max(peak, std::fabs(a[i])); sum += a[i] * a[i]; if (i < 1200) first = std::max(first, std::fabs(a[i])); } double rms = std::sqrt(sum / double(a.size())); printf("  %.1f s, varf %.2f, putere %.3f\n", double(a.size()) / 24000, peak, rms); CHECK(a.size() > 24000 * 55 && a.size() < 24000 * 90); CHECK(peak < .98f && peak > .3f); CHECK(rms > .05 && rms < .25); CHECK(first < .05f); CHECK(std::fabs(a.back()) < .01f); auto& n = garden_notes(); CHECK(n.size() > 150 && std::is_sorted(n.begin(), n.end(), [](auto& x, auto& y) { return x.beat < y.beat; }));
  LARGE_INTEGER f, p, q; QueryPerformanceFrequency(&f); v.restart(); QueryPerformanceCounter(&p); for (int i = 0; i < 500; ++i) v.render(b, 480, 1); QueryPerformanceCounter(&q); printf("  10 s de muzica in %.0f ms\n", double(q.QuadPart - p.QuadPart) * 1000 / double(f.QuadPart));
  wchar_t d[300]; if (!GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) SKIP(); std::ofstream o(std::filesystem::path(d) / L"melodia-flori.wav", std::ios::binary); uint32_t rate = 24000, bytes = uint32_t(a.size() * 2); auto u4 = [&](uint32_t x) { o.write(reinterpret_cast<char*>(&x), 4); }; auto u2 = [&](uint16_t x) { o.write(reinterpret_cast<char*>(&x), 2); }; o << "RIFF"; u4(36 + bytes); o << "WAVEfmt "; u4(16); u2(1); u2(1); u4(rate); u4(rate * 2); u2(2); u2(16); o << "data"; u4(bytes); for (float x : a) u2(uint16_t(int16_t(std::clamp(x * .8f, -1.f, 1.f) * 32767))); }
