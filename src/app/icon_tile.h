// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/apps.h"
#include "ui/canvas.h"
#include <string>
// Toate iconițele pe același pătrat rotunjit. Sigla programului rămâne a lui: dacă are deja o culoare de fond, o întindem până la margini; dacă nu, o așezăm pe alb sau pe negru.
extern const char* const kTilePath;  // pătratul cu colțuri line, pe o plasă de 120
struct IconLook { enum Kind { Free, Solid, Full } kind = Free; uint32_t ground = 0xFFFFFFFF; bool light = false; RectI box; int bright = 128; };  // Solid: marginea are o singură culoare; Full: poză pe tot pătratul; bright: cât de deschis e desenul, 0..255; box: cât ocupă desenul
IconLook study_icon(const Picture&);
Picture tile_icon(const Picture&, int px, bool plain = false);  // plain: culoare simplă, fără luciu
const Picture& own_icon(const std::string& name);  // desenele noastre, din program: lansator, fisiere, dosar, cos...; goală dacă nu există
std::string tinted(const std::string& name, const std::string& theme);  // dosarul are altă culoare la fiecare temă
void draw_icon(Canvas&, const Picture&, RectF, float opacity = 1);
