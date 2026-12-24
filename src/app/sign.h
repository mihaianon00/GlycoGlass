// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/settings.h"
#include "ui/canvas.h"
#include <cstdint>
#include <string>
#include <vector>
// Numele programului scris pe fundal, în stilul fiecărei teme: sticlă, aur cu zăpadă, neon, pastel, frunze.
void write_name(std::vector<uint32_t>& px, int w, int h, const std::string& backdrop);
void draw_mark(Canvas&, Pt middle, float scale, uint32_t letter); void draw_logo(Canvas&, RectF);  // semnul nostru, G din sticlă cu globul cald: numai semnul, sau întreg, pe pătratul lui
RectF name_place(float screen_h);  // unde stă numele, în unități logice, pe un ecran cu înălțimea asta
bool name_fits(const std::string& theme, Therapy, RectI screen);  // pe ecranele mici un panou poate ajunge peste el: atunci nu-l mai scriem
