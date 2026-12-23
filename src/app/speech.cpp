// SPDX-License-Identifier: GPL-3.0-only
#include "app/speech.h"
#include "core/language.h"
#include "core/safely.h"
#include <windows.h>
#include <mmsystem.h>
#include <mutex>
#include <thread>
#include <vector>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Media.SpeechSynthesis.h>
#include <winrt/Windows.Storage.Streams.h>
#pragma comment(lib, "winmm.lib")
using namespace winrt::Windows::Media::SpeechSynthesis;
static std::mutex g_lock; static std::vector<uint8_t> g_wave; static int g_turn = 0;
static VoiceInformation voice() { VoiceInformation r{nullptr}; std::wstring want = speak_english() ? L"en" : L"ro"; for (auto const& v : SpeechSynthesizer::AllVoices()) if (std::wstring(v.Language()).starts_with(want)) { r = v; if (v.Gender() == VoiceGender::Female) break; } return r; }
bool can_speak() { static const bool v = [] { bool ok = false; safely([&] { ok = voice() != nullptr; }); return ok; }(); return v; }
void stop_speaking() { std::lock_guard l(g_lock); ++g_turn; PlaySoundW(nullptr, nullptr, 0); g_wave.clear(); g_wave.shrink_to_fit(); }
std::vector<uint8_t> speech_wave(const std::wstring& t) {  // un fișier .wav în memorie; durează, se cheamă de pe alt fir
  std::vector<uint8_t> b; safely([&] { auto v = voice(); if (!v) return; SpeechSynthesizer s; s.Voice(v); auto a = s.SynthesizeTextToStreamAsync(t).get(); uint32_t n = uint32_t(a.Size()); if (n < 44 || n > 20'000'000) return; winrt::Windows::Storage::Streams::DataReader r(a.GetInputStreamAt(0)); r.LoadAsync(n).get(); b.resize(n); r.ReadBytes(b); }); return b; }
void speak(const std::wstring& t) {
  stop_speaking(); int turn; { std::lock_guard l(g_lock); turn = g_turn; } std::thread([t, turn] { (void)CoInitializeEx(nullptr, COINIT_MULTITHREADED); auto b = speech_wave(t); std::lock_guard l(g_lock); if (b.empty() || turn != g_turn) return; g_wave = std::move(b); PlaySoundW(reinterpret_cast<LPCWSTR>(g_wave.data()), nullptr, SND_MEMORY | SND_ASYNC | SND_NODEFAULT); }).detach();
}
