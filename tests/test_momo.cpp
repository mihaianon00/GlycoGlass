// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/momo_panel.h"
#include "app/speech.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include <windows.h>
#include <objbase.h>
#include <cstring>
#include <thread>
TEST(momo_unwell_always_first) {  // orice semn de rău, scris oricum, duce la adult
  for (auto q : {"mă simt rău", "MA SIMT RAU", "sunt ameţit", "sunt amețită și mi-e foame", "tremur", "mă doare burta", "am vărsat", "nu văd bine", "i feel sick", "I am dizzy", "my head hurts", "i'm shaking"}) { int k = momo_find(q); if (k != kMomoUnwell) printf("  %s -> %d\n", q, k); CHECK(k == kMomoUnwell); }
  auto& v = momo_topics(); CHECK(v[kMomoUnwell].adult); }
TEST(momo_finds_answers) { auto ask = [](const char* q) { int k = momo_find(q); return k < 0 ? std::wstring(L"?") : std::wstring(momo_topics()[size_t(k)].ask); }; auto is = [&](const char* q, size_t k) { bool ok = ask(q) == momo_topics()[k].ask; if (!ok) printf("  %s -> %ls\n", q, ask(q).c_str()); return ok; };
  CHECK(is("ce e glicemia?", 2)); CHECK(is("De ce am diabet", 3)); CHECK(is("ce face insulina", 4)); CHECK(is("de ce port senzor", 5)); CHECK(is("ce e zona verde", 6)); CHECK(is("pot sa mananc ciocolata?", 9)); CHECK(is("pot sa joc fotbal", 10)); CHECK(is("mă doare când mă înțep", 11)); CHECK(is("mi-e frică", 13)); CHECK(is("zi-mi o glumă", 14)); CHECK(is("why do i have diabetes", 3)); CHECK(is("tell me a joke", 14)); CHECK(is("cum iau o stea", 15)); CHECK(is("how do I get stars", 15)); for (auto q : {"cât face doi plus doi", "restaurant", "", "a", "xyz"}) CHECK(momo_find(q) == -1); }
TEST(momo_answers_are_safe) {  // nicio cifră, nicio doză, nimic de luat; cele despre stări trimit la un adult
  auto& v = momo_topics(); CHECK(v.size() == 16); for (auto& m : v) { std::wstring s = m.say; CHECK(s.size() > 40 && s.size() < 210); CHECK(s.find_first_of(L"0123456789") == s.npos); for (auto w : {L"unități", L"units", L"unitati", L"mg"}) CHECK(s.find(w) == s.npos); if (m.adult) CHECK(s.find(L"adult") != s.npos); for (auto w : m.words) for (const char* p = w; *p; ++p) CHECK((*p >= 'a' && *p <= 'z') || *p == ' '); } }
TEST(momo_panel_works) {
  int red = 0, adult = 0, read = 0; std::wstring said; MomoPanel p; p.voice = true; p.refresh = [] {}; p.close = [] {}; p.unwell = [&] { ++red; }; p.adult = [&] { ++adult; }; p.speak = [&](const std::wstring& t) { said = t; ++read; }; int n = 0;
  auto see = [&](const char* theme, auto f) { auto t = find_theme(theme); Canvas c(int(kMomoW * 2), int(kMomoH * 2), 2, t.font); c.fill({0, 0, kMomoW, kMomoH}, 0, t.bright ? 0xDFF1FFFF : 0x14202FFF); Ui u(c, t); build_momo(u, p); for (size_t i = 0; i < u.hots.size(); ++i) { auto& a = u.hots[i].r; CHECK(a.x >= 0 && a.x + a.w <= kMomoW && a.y >= 0 && a.y + a.h <= kMomoH); for (size_t k = i + 1; k < u.hots.size(); ++k) { auto& b = u.hots[k].r; bool hit = a.x < b.x + b.w - .5f && b.x < a.x + a.w - .5f && a.y < b.y + b.h - .5f && b.y < a.y + a.h - .5f; if (hit) printf("  se calcă: %ls / %ls\n", u.hots[i].name.c_str(), u.hots[k].name.c_str()); CHECK(!hit); } } f(u); wchar_t d[300]; if (GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) save_png(std::filesystem::path(d) / ("momo-" + std::to_string(++n) + ".png"), c.pixels(), c.pw(), c.ph()); };
  see("copii", [&](Ui& u) { CHECK(u.press(momo_topics()[4].ask)); }); CHECK(p.topic == 4); see("copii", [&](Ui& u) { CHECK(u.press(ro::kMomoRead)); }); CHECK(read == 1 && said == momo_topics()[4].say); see("copii", [&](Ui& u) { CHECK(u.type(ro::kMomoType, "sunt amețit")); }); CHECK(p.topic == kMomoUnwell && !p.unknown); see("copii", [&](Ui& u) { CHECK(u.press(ro::kUnwell)); CHECK(u.press(ro::kMomoMore)); }); CHECK(red == 1 && p.page == 1); see("copii", [&](Ui& u) { CHECK(u.type(ro::kMomoType, "cât e ceasul pe lună")); }); CHECK(p.unknown); see("copii", [&](Ui& u) { CHECK(u.press(ro::kMomoAdult)); }); CHECK(adult == 1); p.low = true; CHECK(momo_answer(p).find(ro::kMomoLow) != std::wstring::npos); see("copii", [](Ui&) {}); }
TEST(momo_has_a_voice) {  // fără să sune: numai că vocea chiar iese, când Windows o are
  if (!can_speak()) { printf("  fără voce în limba aceasta\n"); return; } size_t n = 0; bool wav = false; std::thread([&] { (void)CoInitializeEx(nullptr, COINIT_MULTITHREADED); auto b = speech_wave(momo_topics()[1].say); n = b.size(); wav = n > 44 && !memcmp(b.data(), "RIFF", 4); CoUninitialize(); }).join(); printf("  voce: %zu octeți\n", n); CHECK(wav && n > 50'000); }
