// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/theme.h"
#include "ui/canvas.h"
// Desenele temei de Crăciun, toate ale noastre. Coordonate logice; niciun desen nu acoperă cifrele.
inline constexpr float kLightsH = 92, kCapUp = 24, kSantaW = 290, kSantaH = 290;
struct Bulb { Pt at; uint32_t color; };
void draw_scene(Canvas&, RectF to);                           // noaptea cu lună, brazi și case; pentru fundal
void draw_wire(Canvas&, float w); std::vector<Bulb> bulbs(float w); void draw_bulb(Canvas&, const Bulb&); void draw_bulb_glow(Canvas&, Pt, uint32_t color);
void draw_santa(Canvas&, Pt feet, float scale); void draw_santa_arm(Canvas&, Pt feet, float scale, float degrees = 0); inline constexpr Pt kShoulder{-48, 46}; inline constexpr float kFeet = 164;
void draw_hat(Canvas&, RectF icon);                           // căciuliță înclinată pe colțul iconiței
void draw_cap(Canvas&, RectF panel, float down, int seed);    // zăpadă pe marginea de sus; coboară cel mult „down”
void draw_flake(Canvas&, Pt, float r, float degrees = 0); void draw_fir(Canvas&, Pt foot, float scale, uint32_t color);
