// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "app/live.h"
#include "core/protocol.h"
#include "core/settings.h"
#include "ui/canvas.h"
struct PieceText { std::wstring main, label; bool struck = false; std::wstring extra; bool warn = false; };  // extra: lângă cifră, mai mic; warn: extra cere atenție
struct Look { bool hidden = false, guard_lost = false, playing = false; int song = 0; const SysInfo* sys = nullptr; const Notices* notes = nullptr; const Live* live = nullptr; bool raised = false, ornament = true; };  // ornament: cununa HUD-ului se desenează aici; fals când are fereastra ei  // playing, song: cutia muzicală, la mia;  hidden: mod discret, fără mouse deasupra
PieceText piece_text(PieceKind, const Snapshot&, const Settings&, int64_t now_ms);
const wchar_t* piece_name(PieceKind);
std::wstring banner_text(const Widget&, const Snapshot&, const Settings&, Look);
RectF content_area(const Widget&, bool banner);
void draw_piece(Canvas&, RectF, const Piece&, const Snapshot&, const Settings&, const Theme&, Look, int64_t now_ms);
void draw_widget(Canvas&, const Widget&, const Snapshot&, const Settings&, const Theme&, Look, int64_t now_ms);
int64_t day_start_ms(int64_t now_ms);  // miezul nopții, ora locală
struct Glance { std::wstring value, delta, age, warn, soon; bool struck = false, old = false, none = false; uint32_t color = 0, soon_color = 0; int trend = -1; };  // glicemia pe scurt, pentru bară și notch; warn: ce e în neregulă
Glance glance(const Snapshot&, const Settings&, const Theme&, bool guard_lost, bool hidden, int64_t now_ms);
