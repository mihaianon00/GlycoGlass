// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ui/panel.h"
// Rândurile de alarme, folosite la prima pornire și în editare.
bool step_threshold(AlarmConfig&, AlarmKind, int dir);  // false = ar strica ordinea sau limita
void alarm_rows(Ui&, RectF, const Settings&, bool full, std::function<void(std::function<void(Settings&)>)> change);
