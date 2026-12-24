// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "ui/panel.h"
// Temele în poze: apeși pe una și se schimbă pe loc. A șasea poză duce la biroul Windows obișnuit.
struct ThemeCard { const char* id; const wchar_t *name, *sub; }; inline constexpr int kThemes = 7; const ThemeCard& theme_card(int); const wchar_t* theme_name(const std::string& id);
inline constexpr int kThumbW = 508, kThumbH = 212; std::vector<uint32_t> theme_thumb(int kind); std::vector<uint32_t> windows_thumb();  // la 200%
std::vector<uint32_t> theme_thumb(int kind, const std::string& colors);  // cu culorile alese pentru ea, oricare ar fi cele de acum
struct Gallery { std::vector<uint32_t> pic[kThemes + 1]; std::string tint[kThemes + 1], drawn[kThemes + 1]; void wear(const Settings&); void forget() { for (auto& p : pic) p = {}; } };  // pozele se desenează o singură dată, cât e deschisă
struct GalleryActions { std::function<void(const std::string&)> pick; std::function<void()> windows, settings; std::string colors; std::function<void(const std::string&, bool done)> paint; std::function<void()> backs; };  // paint: culori noi pentru tema de acum
inline constexpr float kGalleryW = 1130, kGalleryH = 524; void language_switch(Ui&, RectF, const std::function<void(bool english)>&);  // Română | English
float color_chips(Ui&, RectF, const std::string& now, const std::function<void(const std::string&, bool)>&);  // varianta îngustă, din Setări; întoarce unde s-a terminat
void color_row(Ui&, RectF, const std::string& now, const std::function<void(const std::string&, bool)>&);
float theme_cards(Ui&, RectF area, const std::string& now, Gallery&, const std::function<void(const std::string&)>& pick, const std::function<void()>& windows);  // patru pe rând; windows gol: fără a șasea; întoarce unde s-a terminat
void build_gallery(Ui&, const std::string& now, Gallery&, const GalleryActions&);
