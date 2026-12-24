// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/backdrop.h"
#include "app/desk_layer.h"
#include "app/desk_shell.h"
#include "app/christmas.h"
#include "app/glass.h"
#include "app/ring_view.h"
#include "app/hud_view.h"
#include "app/icon_styles.h"
#include "app/pill.h"
#include "app/play_pieces.h"
#include "app/theme_view.h"
#include "app/top_bar.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include "ui/palette.h"
#include <algorithm>
#include <format>
#include <map>
static bool shot(const char* n, Canvas& c) { wchar_t d[300]; auto p = c.pixels(); return !GetEnvironmentVariableW(L"DL_SHOTS", d, 300) || save_png(std::filesystem::path(d) / n, p, c.pw(), c.ph()); }
TEST(sheet_colors_on_hud) {  // fiecare temă cu HUD-ul ei în patru palete; cifrele și culorile lor rămân
  wchar_t d[300]; if (!GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) SKIP(); int64_t now = utc_now_ms(); Snapshot n; for (int i = 48; i >= 0; --i) n.last24h.push_back({now - i * 300'000ll - 60'000, 104, Trend::Flat}); n.delta = -4; Live live; live.sys = {82, 18, 46, 40, false, false, true, true, 181, 512, L""}; live.snap = &n; live.now = now; n.extras.iob_u = 2.1; n.extras.last_dose_u = 4; n.extras.last_dose_ms = now - 95 * 60'000; n.extras.sensor_ms = now - 6 * 86'400'000ll;
  Canvas all(480 * 6, 300 * 7, 1, find_theme("").font); int at = 0; for (auto id : {"sticla", "spatial", "craciun", "flori", "jungla", "copii", "jucatori"}) for (auto col : {"", "calde", "reci", "moderne", "blande", "alese-34"}) { Settings s; s.theme = id; s.fx.holidays = false; set_colors(s, col); wear_colors(s); auto t = find_theme(id); auto w = make_layout(layout_key(t), Therapy::Pens, {0, 28, 1536, 932}); s.widgets = w; auto bg = draw_wall(wall_key(s, id), 1536, 960); Canvas c(1536, 960, 1, t.font, bg.data()); Look l; l.sys = &live.sys; l.live = &live; draw_hud(c, {float(w[0].rc.x), float(w[0].rc.y), float(w[0].rc.w), float(w[0].rc.h)}, hud_items(s, n, l, now), n, s, t, l, now, true); use_palette({}); auto px = c.pixels(); all.picture(px.data(), 1536, 960, {float(at % 6 * 480), float(at / 6 * 300), 480, 300}); ++at; } CHECK(shot("culori-hud.png", all));
}
