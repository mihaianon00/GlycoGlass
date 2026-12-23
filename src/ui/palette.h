// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstdint>
#include <string>
#include <vector>
// Culorile alese de om, puse peste orice temă, la locul unde se desenează. Luminozitatea fiecărei culori rămâne neschimbată, deci tot ce se citea bine se citește la fel.
// Culorile glicemiei, roșul de ajutor și bulinele ferestrelor nu se schimbă niciodată. guard.exe nu cheamă use_palette, deci alarma arată mereu la fel.
enum class Shade { Own, Warm, Cool, Modern, Pastel, Chosen }; inline constexpr int kTones = 6;
struct Palette { Shade tone = Shade::Own; int hue = 200; bool operator==(const Palette&) const = default; };
void use_palette(Palette); Palette palette_now(); void keep_colors(std::vector<uint32_t> rgb);  // keep: 0xRRGGBB care nu se ating
uint32_t toned_rgb(uint32_t rgb); uint32_t toned(uint32_t rgba);
void tone_pixels(std::vector<uint32_t>& argb, int w, int h);  // fundaluri întregi
struct Natural { Natural(); ~Natural(); Natural(const Natural&) = delete; };  // cât trăiește, firul acesta desenează cu culorile adevărate (Momo, butonul roșu)
double luminance_of(uint32_t rgb); std::string palette_id(Palette); Palette palette_from(const std::string&);  // „calde”, „reci”, „moderne”, „blande”, „alese-200”
