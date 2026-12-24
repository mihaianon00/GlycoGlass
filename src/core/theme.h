// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <string>
// Numai aspect. O temă nu știe nimic despre alarme, praguri sau date vechi.
inline constexpr wchar_t kOurFont[] = L"GlycoGlass";  // nu e un font: Canvas alege tăietura potrivită mărimii, din fontul Windows
struct Theme {
  std::string id; uint32_t ink, ok, high, low, panel; float radius; std::wstring font;  // 0xRRGGBBAA
  uint32_t accent = 0xFFC65AFF, accent2 = 0x4FB8FFFF, glass = 0x0E1E30; float tint = 0, light = 110; bool winter = false, neon = false, bright = false; int falls = 0; uint32_t on = 0x06201CFF; std::string icons = "sticla"; uint32_t second = 0x8B5CFFFF; bool wood = false; uint32_t pick = 0x4585FFFF, pick2 = 0x2B63F6FF, on_pick = 0xFFFFFFFF, mark = 0x86B6FFFF;  // icons: setul de iconițe al temei: sticla, cristal, hud, nuanta, neon, simplu; o temă nouă (copii, jucători) își spune aici setul
  // ok: numai „în țintă” și „a mers”; pick, pick2: ce apeși sau e ales, sus și jos; on_pick: scrisul de pe ele; mark: conturul, semnul sau scrisul a ceva ales
  // bright: sticlă deschisă și scris închis; falls: 1 zăpadă, 2 petale, 3 licurici, 4 baloane, 5 scântei; wood: bara e de lemn; second: a doua culoare a liniilor la temele cu neon; on: scrisul peste culoarea „bine”
  //  // neon: linii subțiri, colțuri tăiate și iconițe din contur; glass: 0xRRGGBB, peste fundal cu puterea tint; light: cât de deschisă poate fi sticla, 0..255
};
Theme night(Theme);  // pentru notch, care e mereu negru
Theme find_theme(const std::string& id);  // necunoscut -> "sticla"
