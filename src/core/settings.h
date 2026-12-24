// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/language.h"
#include "core/tips.h"
#include "core/alarm.h"
#include "core/geometry.h"
#include "core/news.h"
#include "core/theme.h"
#include <filesystem>
#include <map>
#include <string>
#include <vector>

enum class Therapy { Pens, Pump, None };
enum class PieceKind { Value, Delta, Predict15, Graph, Age, InRange, MeanToday, Iob, Cob, LastDose, SensorAge, Basal, CannulaAge, InsulinAge, Reservoir, Text, Christmas, MusicBox, Ring, System, Notes, Hud, Machine, PreGame, PlayTime, Board, Stars, Unwell, Momo, SpaceDay, SpaceControl, SpaceKeys };
inline constexpr int kPieceKinds = 32;  // ultimele zece: panourile pentru jucători, cele pentru copii și cele din Spațial
struct Piece { PieceKind kind; RectF rc; std::map<std::string, std::string> opt; bool operator==(const Piece&) const = default; };  // rc: fracțiuni 0..1
struct Widget {
  std::string id; RectI rc; bool on_top = false, discreet = false, locked = false; std::string glass = "clar"; float opacity = 1.0f; int corner = -1; std::vector<Piece> pieces;  // corner -1: cât spune tema
  bool operator==(const Widget&) const = default;
};  // rc: unități logice (96 dpi)
enum class BarItem { Glucose, Iob, LastDose, SensorAge, InRange, MeanToday, Music, Timer, Clock, Battery, System, Disk, Volume };
inline constexpr int kBarItems = 13;
enum class BarHide { Never, Smart, Always };  // mereu vizibilă; se retrage sub ferestre; apare numai cât stă mouse-ul pe ea (așa e de la început)
enum class BarSide { Bottom, Top, Left, Right };
struct Pin { std::wstring name, target; bool operator==(const Pin&) const = default; };  // target: program, scurtătură .lnk sau „shell:AppsFolder\\…”
struct BarSettings {
  bool on = true, hide_taskbar = true, start = true, tray = true, running = true, magnify = true, previews = true, discreet = false, control = true, notices = true, compact = true, spill = true; BarHide hide = BarHide::Always; BarSide side = BarSide::Bottom; int icon = 46, gap = 8; std::string glass = "clar";
  std::vector<BarItem> left{BarItem::Glucose, BarItem::InRange, BarItem::Iob, BarItem::LastDose, BarItem::SensorAge}, right{BarItem::Music, BarItem::System, BarItem::Battery, BarItem::Clock};
  bool pins_ready = false; std::vector<Pin> pins; bool operator==(const BarSettings&) const = default;
};
enum class NotchOver { Small, Full, Hidden };  // cum arată când o fereastră ajunge sub el
enum class NotchTab { Now, Shelf, Copied, Today, Control };
inline constexpr int kNotchTabs = 5;
struct PhoneSettings { bool on = false, first = false; std::string address; int app = -1; bool operator==(const PhoneSettings&) const = default; };  // glicemia direct de la telefon; address gol = îl caut singur; first = întâi telefonul, apoi Nightscout; app: ce aplicație are, în ordinea din ghid
struct NotchSettings { bool on = true, hover = true, clipboard = true, wifi = true, volume = true, battery = true, music = true, clock = true, soon = true; NotchOver over = NotchOver::Small; int timer_min = 25; std::vector<NotchTab> tabs{NotchTab::Now, NotchTab::Shelf, NotchTab::Copied, NotchTab::Today, NotchTab::Control}; bool operator==(const NotchSettings&) const = default; };
enum class HudKey { None, Settings, Music, Files, Launcher, Control, Messages, Assistant, Alarms, Today, Sound, Lock, Themes, Windows, Program, Groups, Help, Browser, Tips };
inline constexpr int kHudKeys = 19; inline constexpr size_t kHudSlots = 8;
struct HudSlot { HudKey key = HudKey::None; std::wstring name, target; bool operator==(const HudSlot&) const = default; };  // name, target: numai la Program
struct HudSettings { bool spin = true, button = true; std::vector<HudSlot> slots{{HudKey::Settings}, {HudKey::Music}, {HudKey::Files}, {HudKey::Launcher}, {HudKey::Control}, {HudKey::Messages}, {HudKey::Assistant}, {HudKey::Alarms}}; bool operator==(const HudSettings&) const = default; };  // patru în stânga, patru în dreapta, de sus în jos; spin: se mișcă sub mouse; button: și în bară
struct TopSettings { bool on = true, glucose = false, menus = true, status = true, clock = true, along = true, power = true; bool operator==(const TopSettings&) const = default; };  // bara de sus; along: apare și dispare odată cu bara de jos
struct OtherSettings { bool dots = true, tint = true, cursor = false, switcher = true, quiet = true; bool operator==(const OtherSettings&) const = default; };  // celelalte programe: buline colorate, rama temei; cursorul nostru; Alt+` comută ferestrele; quiet: widgetul DexMate nu se vede cât datele noastre sunt proaspete
enum class DeskPlace { Theme, Right, Left, Sides, Bottom }; enum class DeskOrder { Groups, Name, Windows };  // Windows: aceeași ordine ca pe biroul Windows
struct DeskSettings { bool on = false, hide = true, names = true, one_click = false, button = true; DeskPlace place = DeskPlace::Theme; DeskOrder order = DeskOrder::Groups; int icon = 46; int pill_x = -1, pill_y = -1; bool menu = true; bool operator==(const DeskSettings&) const = default; };  // on: iconițele stau mereu lângă HUD; button: extensia „Birou” a HUD-ului, deschisă la apăsare; menu: clicul dreapta pe birou deschide meniul nostru; hide: cele din Windows dispar cât rulăm; pill: unde stă pastila în modul Windows, în pixeli
struct GameSettings { std::vector<Pin> games; bool strip = true; int pause_min = 90, corner = 0; bool stats = true; bool operator==(const GameSettings&) const = default; };  // games: jocurile alese; strip: banda mică din timpul jocului; stats: starea calculatorului în ea și sub bara din mijloc; pause_min: după cât propunem o pauză, 0 = niciodată; corner: 0 mijloc, 1 stânga, 2 dreapta
std::string default_assistant(bool english); std::vector<std::string> default_stars(bool english);  // cele puse de noi se schimbă odată cu limba; cele scrise de om, niciodată
inline constexpr int kStars = 5; struct KidSettings { int snack = -1; std::string adult, phone; std::vector<std::string> stars = default_stars(speak_english()); bool operator==(const KidSettings&) const = default; };  // snack: ora gustării, în minute de la miezul nopții; adult, phone: pe cine cheamă copilul
enum class AskBy { Unset, Google, Duck, Search, Key, Page };  // Unset: întrebăm la prima folosire; Google: Modul AI; Search: numai căutare; Key: cheia omului; Page: pagina lui de pe laptop
enum class ApiKind { OpenAi, Anthropic };  // OpenAi: și Ollama, LM Studio, OpenRouter, Mistral
struct AssistantSettings { bool on = true, narrow_window = true; std::string name = default_assistant(speak_english()), url, api = "http://localhost:11434/v1", model; AskBy by = AskBy::Unset; ApiKind kind = ApiKind::OpenAi; bool iris = true, momo = true; bool operator==(const AssistantSettings&) const = default; };
struct FxSettings {  // temele de sărbătoare; holidays numai cu acordul omului
  bool on = true, snow = true, lights = true, santa = true, hats = true, caps = true, battery = true, holidays = false, santa_left = false; int amount = 1; float volume = .35f; bool song = true; int times = 3; bool bell = true; float bell_at = -1; bool calm = false; /* calm: melodia temei Flori pornește odată cu tema */ bool operator==(const FxSettings&) const = default;
};
struct LookSettings { bool backdrop = true, tiles = true, joined = true, space = true; std::string icons; std::map<std::string, std::string> tints, pictures; bool recent = true, name = true; bool operator==(const LookSettings&) const = default; };  // backdrop: fundalul temei în locul celui din Windows; tiles: iconițe pe același pătrat; joined: bara dintr-o bucată; space: Alt+Spațiu deschide lansatorul; recent: lansatorul arată programele folosite ultima dată; name: numele programului pe fundal; pictures: fundalul ales pentru fiecare temă în parte, lipsă = al temei, „windows” = cel din Windows; icons: sticla, neon, simplu, gol = ale temei; tints: culorile alese pentru fiecare temă în parte
enum class HelpBy { None, Ntfy, Telegram, Address };  // cum pleacă mesajul singur: notificare pe telefon, Telegram, sau serviciul ales de om
struct HelpSettings { bool agreed = false, automatic = false, values = true, clear = true, button = true; HelpBy by = HelpBy::None; int wait_min = 5; std::string person, place, address, contact, phone, topic, server = "https://ntfy.sh", chat, chat_name, hook; bool operator==(const HelpSettings&) const = default; };  // agreed: omul a fost de acord ca datele să plece; values: și cifrele, nu numai chemarea; clear: anunță și când a trecut; cheile stau în Credential Manager
struct GroupLink { std::string name, link; bool operator==(const GroupLink&) const = default; }; inline constexpr size_t kMaxGroups = 10; bool group_address(const std::string&);  // numai https
struct Settings {
  int version = 7; Therapy therapy = Therapy::Pens; bool mmol = false; int target_lo = 70, target_hi = 180; int low_carbs = 0;  /* câți carbohidrați rapizi a stabilit omul cu medicul, în grame; 0 = nu a spus */
  AlarmConfig alarms; bool hide_stale_warning = false; std::string ns_url; PhoneSettings phone; std::string theme = "sticla"; bool setup_done = false; int setup_step = 0, terms = 0; bool link_button = true; /* avertizarea acceptată, ro::kTerms */ std::vector<Widget> widgets; BarSettings bar; NotchSettings notch; AssistantSettings assistant; FxSettings fx; LookSettings look; std::string layout; std::map<std::string, std::vector<Widget>> kept; int made_w = 0, made_h = 0; std::map<std::string, std::map<std::string, RectI>> screens; bool hud_ready = false, panels_ready = false; GameSettings game; KidSettings kids; HelpSettings help; TipSettings tips; NewsSettings news; std::vector<GroupLink> groups{{"CGM pentru Diabet", "https://www.facebook.com/groups/718883216125223/"}, {"Noi și diabetul (tip 1)", "https://www.facebook.com/groups/noisidiabetul/"}}; bool groups_button = true; HudSettings hud; TopSettings top; OtherSettings others; DeskSettings desk; bool windows = false; int side_was = -1;  // hud_ready: widgetul mare a fost înlocuit; layout: a cui e aranjarea de acum — gol e a omului; Spațial, Copii și Jucători o au pe a lor; celelalte stau în „kept” și revin neschimbate
  bool operator==(const Settings&) const = default;
};
std::vector<Widget> default_layout(Therapy); std::vector<Widget> ring_layout(Therapy, RectI area); std::vector<Widget> spatial_layout(Therapy, RectI area); std::vector<Widget> hud_layout(Therapy, RectI area); std::vector<Widget> game_layout(Therapy, RectI area); std::vector<Widget> kids_layout(Therapy, RectI area); std::string layout_key(const Theme&); std::vector<Widget> make_layout(const std::string& key, Therapy, RectI area);  // HUD-ul la mijloc și un mic panou cu detalii
Settings as_windows(const Settings&);  // ce se vede în modul Windows: nimic de-al nostru; alegerile omului rămân în original
bool has_hud(const Settings&); void adopt_hud(Settings&, RectI area); void adopt_panels(Settings&, RectI area);  // o singură dată: HUD-ul ia locul widgetului mare, apoi panourile de diabet iau locul celui mic; ce și-a făcut omul rămâne
Settings load_settings(const std::filesystem::path& dir);  // fișier stricat -> ultima copie bună -> valori implicite
bool save_settings(const std::filesystem::path& dir, const Settings&);
std::string export_layout(const Settings&);
bool import_layout(Settings&, const std::string& json);
bool needs_confirm(const Settings& before, const Settings& after);
std::string piece_id(PieceKind);
bool local_address(const std::string& url);  // asistentul e deschis numai de pe acest laptop
