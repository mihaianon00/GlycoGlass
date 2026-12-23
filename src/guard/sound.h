// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/alarm.h"
#include <vector>
struct Note { float hz; int ms; };                                   // hz 0 = pauză
struct Tone { std::vector<Note> notes; int repeat_ms; };
Tone tone_for(AlarmKind);
std::vector<float> render_tone(const Tone&, float volume, int rate);  // mono
enum class SoundResult { Playing, NoDevice, Muted };
SoundResult play_alarm(AlarmKind, float volume);  // repetă până la stop_alarm; nu schimbă volumul Windows
SoundResult play_once(AlarmKind, float volume);   // butonul „Ascultă”
void stop_alarm();
