// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/hud_view.h"
// Partea desenată a temelor pentru copii și pentru jucători.
uint32_t kid_color(int i); uint32_t game_color(int i);  // câte opt culori
void draw_ears(Canvas&, Pt, float r, int kind, uint32_t color, uint32_t inner, float wiggle = 0);  // 0 urs, 1 pisică, 2 iepure, 3 șoricel
enum class Mood { Happy, Awake, Asleep }; Mood mood_of(const Glance&, const Snapshot&, const Settings&, bool hidden);  // bucuroasă în țintă, atentă în afara ei, adormită fără date
void draw_drop(Canvas&, Pt, float k, Mood);  // mascota: o picătură
void kids_ornament(Canvas&); void game_ornament(Canvas&);  // în jurul lui (0, 0)
void kids_button(Canvas&, Pt, float r, size_t slot, uint32_t mark, float part, float turn, bool hot);
void game_button(Canvas&, Pt, float r, uint32_t color, float part, float turn, bool hot);
void game_core(Canvas&, Pt, const Theme&, float ring); void draw_level(Canvas&, Pt, const Theme&, int percent);  // bara de experiență: cât timp a fost glicemia în țintă azi
std::string chamfer(float x, float y, float w, float h, float cut);  // colțuri tăiate toate patru
