// SPDX-License-Identifier: GPL-3.0-only
#include "core/settings.h"
using enum PieceKind;
Theme night(Theme t) { if (t.bright) { t.ink = 0xFFF0F6FF; t.ok = 0x86EBC8FF; t.high = 0xFFC65AFF; t.low = 0xFF8A9AFF; t.accent = 0xFF9CC2FF; t.on = 0x06201CFF; t.bright = false; } return t; }
static Theme base_theme(const std::string& id) {
  if (id == "craciun") return {"craciun", 0xFFFFFFFF, 0x7DF5C3FF, 0xFFD05AFF, 0xFF8A90FF, 0x0B1840FF, 30, L"Segoe UI Variable Display", 0xFFE08AFF, 0x7FB4FFFF, 0x0B1840, .55f, 54, true, false, false, 1};
  if (id == "holo") return {"holo", 0xEAFBFFFF, 0x3DFFC8FF, 0xFFC65AFF, 0xFF7A90FF, 0x060E18FF, 2, L"Segoe UI Variable Display", 0x22E3FFFF, 0x4FC3FFFF, 0x050B14, .74f, 44, false, true};
  if (id == "flori") return {"flori", 0x4A2140FF, 0x0A6E55FF, 0x9A4A00FF, 0xB8143AFF, 0xFFF3F8FF, 30, L"Segoe UI Variable Display", 0xC93A78FF, 0x7A4FD0FF, 0xFFF4F8, .62f, 226, false, false, true, 2, 0xFFFFFFFF};
  if (id == "jungla") return {"jungla", 0xF4FFE6FF, 0x9DF57AFF, 0xFFD05AFF, 0xFF9A90FF, 0x06231AFF, 28, L"Segoe UI Variable Display", 0xF6DE6AFF, 0x58D6B0FF, 0x06291E, .46f, 62, false, false, false, 3};
  if (id == "copii") return {"copii", 0x2B2A6BFF, 0x07663DFF, 0x8F3D00FF, 0xAE0F35FF, 0xF4FAFFFF, 34, L"Segoe UI Variable Display", 0x6A3FE0FF, 0xE0457FFF, 0xF2F9FF, .68f, 232, false, false, true, 4, 0xFFFFFFFF};
  if (id == "jucatori") return {"jucatori", 0xF6F7FBFF, 0x4DFFA0FF, 0xFFC23AFF, 0xFF7A8AFF, 0x0A0B10FF, 2, L"Segoe UI Variable Display", 0xB6FF3BFF, 0x38C6FFFF, 0x0B0C12, .78f, 42, false, true, false, 5};
  return {"sticla", 0xF4F8FBFF, 0x5CF0D8FF, 0xFFC65AFF, 0xFF6B78FF, 0x0E1E30FF, 30, L"Segoe UI Variable Display"};
}
Theme find_theme(const std::string& id) { auto t = base_theme(id); t.icons = t.id == "copii" ? "animale" : t.id == "jucatori" ? "led" : t.neon ? "neon" : t.id == "sticla" ? "sticla" : "hud"; if (t.id == "jucatori") t.second = 0xFF3CC8FF; t.wood = t.id == "copii"; return t; }  // globuri la Crăciun, flori la Flori, frunze la Junglă
std::vector<Widget> default_layout(Therapy t) {
  Widget g; g.id = "glicemie"; g.rc = {40, 64, 560, 366};
  g.pieces = {{Age, {.05f, .04f, .90f, .09f}, {}}, {Value, {.05f, .14f, .45f, .30f}, {}}, {Delta, {.52f, .15f, .43f, .13f}, {}}, {Predict15, {.52f, .29f, .43f, .13f}, {}}, {Graph, {.05f, .47f, .90f, .49f}, {}}};
  std::vector<PieceKind> k = t == Therapy::Pens ? std::vector{Iob, LastDose, SensorAge} : t == Therapy::Pump ? std::vector{Iob, Basal, Reservoir, CannulaAge, SensorAge} : std::vector{InRange, MeanToday, SensorAge};
  Widget d; d.id = "detalii"; d.rc = {40, 446, 560, 96};
  float w = .94f / float(k.size());
  for (size_t i = 0; i < k.size(); ++i) d.pieces.push_back({k[i], {.03f + w * float(i), .12f, w - .01f, .76f}, {}});
  return {g, d};
}
std::vector<Widget> holo_layout(Therapy t, RectI a) {  // inelul la mijloc, câte două panouri pe laturi; jos rămâne loc pentru bară
  int room = std::max(420, a.h - 46 - 100), side = std::clamp((a.w - 460) / 2 - 70, 230, 300), ring = std::clamp(std::min(room, a.w - 2 * (side + 64)), 380, 600), top = a.y + 46 + (room - ring) / 2, gap = 22, h1 = (ring - gap) * 54 / 100, h2 = ring - gap - h1; int L = a.x + 44, R = a.x + a.w - 44 - side; std::vector<Widget> v;
  int hw = std::min(a.w - 2 * (44 + side + 8), 1060), hh = std::min(hw * 730 / 1060, room); Widget r; r.id = "hud"; r.rc = {a.x + (a.w - hw) / 2, a.y + 46 + (room - hh) / 2, hw, hh}; r.glass = "fara"; r.pieces = {{Hud, {0, 0, 1, 1}, {}}}; v.push_back(r);
  auto box = [&](const char* id, const char* name, RectI rc) { Widget w; w.id = id; w.rc = rc; w.pieces = {{Text, {.07f, .055f, .86f, .11f}, {{"text", name}, {"size", ".9"}}}}; return w; }; auto s = box("holo-sistem", "SISTEM", {L, top, side, h1}); s.pieces.push_back({System, {.07f, .21f, .86f, .74f}, {}}); v.push_back(s); auto n = box("holo-notificari", "NOTIFICĂRI", {L, top + h1 + gap, side, h2}); n.pieces.push_back({Notes, {.07f, .23f, .86f, .72f}, {}}); v.push_back(n);
  auto d = box("holo-diabet", "DIABET", {R, top, side, h1}); std::vector<PieceKind> k = t == Therapy::Pens ? std::vector{InRange, MeanToday, Iob, LastDose, SensorAge} : t == Therapy::Pump ? std::vector{InRange, Iob, Basal, Reservoir, CannulaAge} : std::vector{InRange, MeanToday, SensorAge}; for (size_t i = 0; i < k.size(); ++i) d.pieces.push_back({k[i], {.07f, .21f + .148f * float(i), .86f, .135f}, {}}); v.push_back(d); auto g = box("holo-grafic", "ULTIMELE 4 ORE", {R, top + h1 + gap, side, h2}); g.pieces.push_back({Graph, {.04f, .20f, .92f, .76f}, {}}); v.push_back(g); return v;
}
// Jucători: aceeași așezare ca la Holo, cu datele de joc în panouri
static Widget box_of(const char* id, const char* name, RectI rc) { Widget w; w.id = id; w.rc = rc; float line = std::min(.30f, 34.f / float(rc.h)); w.pieces = {{Text, {.07f, line * .45f, .86f, line}, {{"text", name}, {"size", ".9"}}}}; return w; }
std::vector<Widget> game_layout(Therapy t, RectI a) {
  auto v = holo_layout(t, a); if (v.size() < 5) return v; auto L1 = v[1].rc, L2 = v[2].rc, R1 = v[3].rc, R2 = v[4].rc; v.resize(1); auto s = box_of("joc-sistem", "SISTEM", L1); s.pieces.push_back({Machine, {.07f, .16f, .86f, .80f}, {}}); v.push_back(s); auto g = box_of("joc-grafic", "ULTIMELE 4 ORE", L2); g.pieces.push_back({Graph, {.04f, .20f, .92f, .76f}, {}}); v.push_back(g);
  auto p = box_of("joc-inainte", "ÎNAINTE DE MECI", R1); p.pieces.push_back({PreGame, {.07f, .16f, .86f, .79f}, {}}); v.push_back(p); int gap = 18, h = (R2.h - gap) * 46 / 100; auto c = box_of("joc-timp", "TIMP DE JOC", {R2.x, R2.y, R2.w, h}); c.pieces.push_back({PlayTime, {.07f, .40f, .86f, .52f}, {}}); v.push_back(c); Widget d; d.id = "joc-diabet"; d.rc = {R2.x, R2.y + h + gap, R2.w, R2.h - h - gap}; int i = 0; for (auto k : t == Therapy::None ? std::vector{MeanToday, SensorAge} : std::vector{LastDose, SensorAge}) d.pieces.push_back({k, {.07f, .10f + .42f * float(i++), .86f, .38f}, {}}); v.push_back(d); return v;
}
// Copii: HUD-ul la mijloc, Momo pe panoul din stânga, stelele și butonul roșu în dreapta
std::vector<Widget> kids_layout(Therapy t, RectI a) {
  auto v = holo_layout(t, a); if (v.size() < 5) return v; int side = v[1].rc.w, L = v[1].rc.x - 14, R = v[3].rc.x + 14, top = a.y + 150, low = a.y + a.h - 118, all = low - top; v.resize(1); int mh = std::clamp(all * 20 / 100, 96, 138), dh = std::clamp(all * 22 / 100, 104, 150), bh = all - mh - dh - 12;
  auto wood = [&](const char* id, RectI rc) { Widget w; w.id = id; w.rc = rc; w.glass = "lemn"; return w; }; auto b = wood("copii-panou", {L, top + mh, side, bh}); b.pieces = {{Board, {.07f, .07f, .86f, .26f}, {}}, {Graph, {.03f, .36f, .93f, .57f}, {}}}; v.push_back(b); Widget m; m.id = "copii-momo"; m.rc = {L, top, side, mh}; m.glass = "fara"; m.pieces = {{Momo, {0, 0, 1, 1}, {}}}; v.push_back(m);
  auto d = wood("copii-detalii", {L, top + mh + bh + 12, side, dh}); std::vector<PieceKind> k = t == Therapy::None ? std::vector{InRange, SensorAge} : std::vector{Iob, SensorAge}; for (size_t i = 0; i < k.size(); ++i) d.pieces.push_back({k[i], {.07f, .10f + .40f * float(i), .86f, .37f}, {}}); v.push_back(d);
  int sh = std::clamp(all * 34 / 100, 176, 216), y = top + std::max(0, all * 14 / 100); auto s = wood("copii-stele", {R, y, side, sh}); s.pieces = {{Stars, {.06f, .07f, .88f, .85f}, {}}}; v.push_back(s); Widget u; u.id = "copii-ajutor"; u.rc = {R, y + sh + 18, side, 84}; u.glass = "fara"; u.pieces = {{Unwell, {0, 0, 1, 1}, {}}}; v.push_back(u); return v;
}
std::string layout_key(const Theme& t) { return t.id == "copii" || t.id == "jucatori" ? t.id : t.neon ? "holo" : ""; }
std::vector<Widget> make_layout(const std::string& k, Therapy t, RectI a) { return k == "holo" ? holo_layout(t, a) : k == "copii" ? kids_layout(t, a) : k == "jucatori" ? game_layout(t, a) : hud_layout(t, a); }
bool has_hud(const Settings& s) { for (auto& w : s.widgets) for (auto& p : w.pieces) if (p.kind == Hud) return true; return false; }
std::vector<Widget> hud_layout(Therapy t, RectI a) {  // Sticlă, Crăciun, Flori, Junglă: HUD-ul la mijloc, graficul și ziua de azi în stânga, insulina și senzorul în dreapta; sus rămâne loc pentru numele de pe fundal
  auto v = holo_layout(t, a); auto L1 = v[1].rc, L2 = v[2].rc, R = v[3].rc; v.resize(1); int low = L2.y + L2.h, all = std::max(246, (low - L1.y) * 66 / 100), gap = 14, day = std::clamp(all * 22 / 100, 64, 86); auto g = box_of("diabet-grafic", "ULTIMELE 4 ORE", {L1.x, low - all, L1.w, all - gap - day}); g.pieces.push_back({Graph, {.04f, .19f, .92f, .77f}, {}}); v.push_back(g);
  Widget z; z.id = "diabet-azi"; z.rc = {L1.x, low - day, L1.w, day}; z.pieces = {{InRange, {.05f, .13f, .44f, .74f}, {}}, {MeanToday, {.51f, .13f, .44f, .74f}, {}}}; v.push_back(z);
  auto k = t == Therapy::Pens ? std::vector{Iob, LastDose, SensorAge} : t == Therapy::Pump ? std::vector{Iob, Basal, Reservoir, CannulaAge, SensorAge} : std::vector{Predict15, SensorAge}; int n = int(k.size()), h = std::min(all, 60 + n * 66); auto d = box_of("diabet-date", "DIABET", {R.x, low - h, R.w, h}); float top = 52.f / float(h), step = (1 - top - 8.f / float(h)) / float(n); for (int i = 0; i < n; ++i) d.pieces.push_back({k[size_t(i)], {.05f, top + step * float(i), .90f, step * .90f}, {}}); v.push_back(d); return v;
}
