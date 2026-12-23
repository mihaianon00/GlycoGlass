// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/pieces.h"
#include "ui/panel.h"
// Panourile temelor pentru jucători și pentru copii.
void hand_sign(Canvas&, Pt middle, float size, uint32_t);
void draw_monkey(Canvas&, Pt at, float s, bool hang, bool happy = true);  // Momo; at: mijlocul trunchiului
struct MomoSay { std::wstring hello, line; bool happy = true; }; MomoSay momo_say(const Snapshot&, const Settings&, const DayState&, Look, int64_t now, int turn);  // nu dă sfaturi și nu laudă numărul
std::wstring zone_text(const Snapshot&, const Settings&, Look, int64_t now, int& state);  // state: 0 în țintă, -1 sub, 1 peste, 2 fără date
enum class Check { Ok, Ask, Bad }; struct CheckRow { std::wstring name, value; Check state = Check::Ok; }; std::vector<CheckRow> game_checks(const Snapshot&, const Settings&, Look, int64_t now);  // mereu patru
bool play_piece(PieceKind); bool play_button(PieceKind);   // play_button: se poate apăsa pe ea
void draw_play_piece(Canvas&, RectF, const Piece&, const Snapshot&, const Settings&, const Theme&, Look, int64_t now); std::wstring play_signature(PieceKind, const Snapshot&, const Settings&, Look, int64_t now);
enum class StarLook { Empty, Asked, Gold }; void draw_star(Canvas&, Pt, float s, StarLook); inline StarLook star_look(const DayState& d, int i) { return d.stars >> i & 1 ? StarLook::Gold : d.asked >> i & 1 ? StarLook::Asked : StarLook::Empty; }
inline constexpr int kHitSweet = 3, kHitAdult = kStars, kHitGame = 10; int play_hit(PieceKind, float w, float h, float x, float y);  // -1: nimic; la stele 0..4, iar jos kHitAdult
std::vector<uint32_t> wood_board(int w, int h, float scale, const Theme&, float radius);  // panou de lemn; ramă și margine groasă jos
void draw_wood_bar(Canvas&, RectF, float radius);
std::wstring play_time_text(int64_t ms);
