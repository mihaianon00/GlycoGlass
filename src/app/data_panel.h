// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/my_data.h"
#include "ui/panel.h"
// „Datele mele”: ce se ține pe laptop, ce pleacă de aici și cum le ștergi.
inline constexpr float kDataW = 780, kDataH = 640;
struct DataView { DataSize size[kDataKinds]; bool keys[6] = {}; std::wstring note; int asking = 0; std::function<void()> refresh, copy, forget_history, forget_all, close; };  // keys: Nightscout, Telegram, serviciul propriu, asistentul; asking: 1 istoricul, 2 tot
std::vector<std::pair<std::wstring, std::wstring>> what_leaves(const Settings&);  // cine și ce primește, din setările de acum
void build_data(Ui&, const Settings&, DataView&);
