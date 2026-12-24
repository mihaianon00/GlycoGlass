// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/geometry.h"
#include "core/settings.h"
#include <functional>
#include <windows.h>
#include <filesystem>
#include <span>
#include <string>
#include <vector>
struct AppId { std::wstring aumid, exe; bool operator==(const AppId&) const = default; };
struct AppWindow { HWND h = nullptr; std::wstring title; AppId id; bool minimized = false; };
struct WindowFacts { bool visible = true, cloaked = false, owned = false, tool = false, app_style = false, no_activate = false, titled = true; std::wstring cls; };
struct BarApp { std::wstring name, target; AppId id; bool pinned = false, active = false; std::vector<HWND> windows; int badge = 0; };  // badge: câte notificări are
struct KnownPin { Pin pin; AppId id; };
bool is_app_window(const WindowFacts&);
bool same_app(const AppId& pin, const AppId& window);
std::vector<BarApp> merge_apps(const std::vector<KnownPin>&, const std::vector<AppWindow>&, HWND front, bool show_running, const std::vector<BarApp>& before);  // ordinea rămâne stabilă
std::vector<AppWindow> list_windows();                          // de sus în jos
bool describe_window(HWND, AppWindow&);                         // false = nu e fereastră de program
RectI frame_of(HWND);                                           // marginea vizibilă, în pixeli
AppId identify(const std::wstring& target);
std::wstring app_name(const AppId&, const std::wstring& title); // numele frumos al unui program pornit
std::wstring pin_target(const AppId&);
std::vector<Pin> windows_pins(const std::filesystem::path& keep = {});  // ce e deja fixat în bara Windows, în aceeași ordine; keep: unde copiem scurtăturile, ca să rămână și dacă le scoți din Windows
std::wstring pin_place(const std::wstring& parsed);            // ce spune Windows despre o fixare -> ce pornim noi
std::vector<std::vector<uint8_t>> pin_list(std::span<const uint8_t> blob);  // lista Windows, desfăcută cu grijă: orice e stricat se oprește acolo
inline constexpr wchar_t kFilesAumid[] = L"Microsoft.Windows.Explorer";  // fereastra noastră de fișiere se adună în bară la același loc cu exploratorul
bool launch_app(const std::wstring& target, const std::wstring& file = L"");
void show_window(HWND);
struct Picture { int w = 0, h = 0; std::vector<uint32_t> px; bool empty() const { return px.empty(); } };  // BGRA premultiplicat
Picture app_icon(const std::wstring& target, HWND window, int px);
Picture picture_of(HBITMAP); Picture without_frame(Picture);  // scoate iconița de 48 din rama goală pusă de Windows
Picture plate_fit(Picture, const std::function<Picture(int)>& bigger);  // pe Windows 10 iconițele Microsoft stau pe un pătrat de o culoare, cu semnul foarte mic sau lipit de margine: îl aducem la mărimea celorlalte
