// SPDX-License-Identifier: GPL-3.0-only
#include "core/settings.h"
#include "ui/palette.h"
#include "core/json.h"
#include <windows.h>
#include <algorithm>
#include <format>
#include <fstream>
#include <sstream>
namespace fs = std::filesystem;
using js::JsonArray; using js::JsonObject;

static const char* kIds[kPieceKinds] = {"value", "delta", "predict15", "graph", "age", "in_range", "mean_today", "iob", "cob", "last_dose", "sensor_age", "basal", "cannula_age", "insulin_age", "reservoir", "text", "christmas", "music_box", "ring", "system", "notes", "hud", "machine", "pregame", "playtime", "board", "stars", "unwell", "momo", "space_day", "space_control", "space_keys"};
std::string piece_id(PieceKind k) { return kIds[int(k)]; }

static JsonObject rule(const AlarmRule& r) { JsonObject o; o.Insert(L"on", js::b(r.on)); o.Insert(L"threshold", js::n(r.threshold)); o.Insert(L"sound", js::b(r.sound)); o.Insert(L"snooze_min", js::n(r.snooze_min)); return o; }
static void read_rule(const JsonObject& a, const wchar_t* k, AlarmRule& r, int lo, int hi, int max_snooze) {
  auto o = js::obj(a, k); if (!o) return;
  r.on = js::boolean(*o, L"on").value_or(r.on); r.sound = js::boolean(*o, L"sound").value_or(r.sound);
  if (auto v = js::num(*o, L"threshold"); v && *v >= lo && *v <= hi) r.threshold = int(*v);
  if (auto v = js::num(*o, L"snooze_min"); v && *v >= 1 && *v <= max_snooze) r.snooze_min = int(*v);
}
static JsonArray widgets_json(const std::vector<Widget>& ws) {
  JsonArray a;
  for (auto& w : ws) {
    JsonObject o; o.Insert(L"id", js::s(w.id)); o.Insert(L"x", js::n(w.rc.x)); o.Insert(L"y", js::n(w.rc.y)); o.Insert(L"w", js::n(w.rc.w)); o.Insert(L"h", js::n(w.rc.h));
    o.Insert(L"on_top", js::b(w.on_top)); o.Insert(L"discreet", js::b(w.discreet)); o.Insert(L"locked", js::b(w.locked)); o.Insert(L"glass", js::s(w.glass)); o.Insert(L"opacity", js::n(w.opacity)); o.Insert(L"corner", js::n(w.corner));
    JsonArray ps;
    for (auto& p : w.pieces) {
      JsonObject q; q.Insert(L"kind", js::s(piece_id(p.kind))); q.Insert(L"x", js::n(p.rc.x)); q.Insert(L"y", js::n(p.rc.y)); q.Insert(L"w", js::n(p.rc.w)); q.Insert(L"h", js::n(p.rc.h));
      JsonObject m; for (auto& [k, v] : p.opt) m.Insert(winrt::to_hstring(k), js::s(v)); q.Insert(L"opt", m); ps.Append(q);
    }
    o.Insert(L"pieces", ps); a.Append(o);
  }
  return a;
}
static std::vector<Widget> read_widgets(const JsonArray& a) {
  std::vector<Widget> r;
  for (auto const& v : a) {
    if (v.ValueType() != js::JsonValueType::Object) continue;
    auto o = v.GetObject(); auto i = [&](const wchar_t* k, int d) { return int(std::clamp(js::num(o, k).value_or(d), -30000.0, 30000.0)); };
    Widget w; w.id = js::str(o, L"id").value_or(std::format("w{}", r.size() + 1)); w.rc = {i(L"x", 40), i(L"y", 64), std::clamp(i(L"w", 560), 160, 4000), std::clamp(i(L"h", 366), 80, 4000)};
    w.on_top = js::boolean(o, L"on_top").value_or(false); w.discreet = js::boolean(o, L"discreet").value_or(false); w.locked = js::boolean(o, L"locked").value_or(false); w.glass = js::str(o, L"glass").value_or("clar"); w.opacity = float(std::clamp(js::num(o, L"opacity").value_or(1), 0.2, 1.0)); w.corner = std::clamp(i(L"corner", -1), -1, 60);
    if (auto ps = js::arr(o, L"pieces")) for (auto const& pv : *ps) {
      if (pv.ValueType() != js::JsonValueType::Object) continue;
      auto q = pv.GetObject(); auto id = js::str(q, L"kind").value_or(""); auto it = std::find(kIds, kIds + kPieceKinds, id); if (it == kIds + kPieceKinds) continue;
      auto f = [&](const wchar_t* k) { return float(std::clamp(js::num(q, k).value_or(0), 0.0, 1.0)); };
      Piece p{PieceKind(it - kIds), {f(L"x"), f(L"y"), f(L"w"), f(L"h")}, {}};
      if (p.rc.w < .02f || p.rc.h < .02f) continue;
      if (auto m = js::obj(q, L"opt")) for (auto const& kv : *m) if (kv.Value().ValueType() == js::JsonValueType::String) p.opt[winrt::to_string(kv.Key())] = winrt::to_string(kv.Value().GetString());
      w.pieces.push_back(std::move(p));
    }
    r.push_back(std::move(w));
  }
  return r;
}
static const char* kBarIds[kBarItems] = {"glucose", "iob", "last_dose", "sensor_age", "in_range", "mean_today", "music", "timer", "clock", "battery", "system", "disk", "volume"};
static const char* kTabIds[kNotchTabs] = {"now", "shelf", "copied", "today", "control"};
template <class E> static JsonArray ids(const std::vector<E>& v, const char* const* names) { JsonArray a; for (auto x : v) a.Append(js::s(names[int(x)])); return a; }
template <class E> static void read_ids(const JsonObject& o, const wchar_t* k, const char* const* names, int count, std::vector<E>& out, const std::vector<E>* other = nullptr) {  // necunoscute și dubluri: sărite
  auto a = js::arr(o, k); if (!a) return; out.clear();
  for (auto const& v : *a) { if (v.ValueType() != js::JsonValueType::String) continue; auto id = winrt::to_string(v.GetString()); auto it = std::find(names, names + count, id); if (it == names + count) continue; auto e = E(it - names); if (std::find(out.begin(), out.end(), e) == out.end() && (!other || std::find(other->begin(), other->end(), e) == other->end())) out.push_back(e); }
}
static JsonObject bar_json(const BarSettings& b) {
  JsonObject o; o.Insert(L"on", js::b(b.on)); o.Insert(L"hide_taskbar", js::b(b.hide_taskbar)); o.Insert(L"start", js::b(b.start)); o.Insert(L"tray", js::b(b.tray)); o.Insert(L"running", js::b(b.running)); o.Insert(L"magnify", js::b(b.magnify)); o.Insert(L"previews", js::b(b.previews)); o.Insert(L"discreet", js::b(b.discreet)); o.Insert(L"control", js::b(b.control)); o.Insert(L"notices", js::b(b.notices)); o.Insert(L"compact", js::b(b.compact)); o.Insert(L"spill", js::b(b.spill));
  o.Insert(L"hide", js::n(int(b.hide))); o.Insert(L"icon", js::n(b.icon)); o.Insert(L"side", js::n(int(b.side))); o.Insert(L"gap", js::n(b.gap)); o.Insert(L"glass", js::s(b.glass)); o.Insert(L"left", ids(b.left, kBarIds)); o.Insert(L"right", ids(b.right, kBarIds)); o.Insert(L"pins_ready", js::b(b.pins_ready));
  JsonArray p; for (auto& x : b.pins) { JsonObject q; q.Insert(L"name", js::JsonValue::CreateStringValue(x.name)); q.Insert(L"target", js::JsonValue::CreateStringValue(x.target)); p.Append(q); } o.Insert(L"pins", p); return o;
}
static void read_bar(const JsonObject& o, BarSettings& b) {
  auto f = [&](const wchar_t* k, bool& v) { v = js::boolean(o, k).value_or(v); }; f(L"on", b.on); f(L"hide_taskbar", b.hide_taskbar); f(L"start", b.start); f(L"tray", b.tray); f(L"running", b.running); f(L"magnify", b.magnify); f(L"previews", b.previews); f(L"discreet", b.discreet); f(L"pins_ready", b.pins_ready); f(L"control", b.control); f(L"notices", b.notices); f(L"compact", b.compact); f(L"spill", b.spill);
  if (auto v = js::num(o, L"hide"); v && *v >= 0 && *v <= 2) b.hide = BarHide(int(*v)); b.icon = int(std::clamp(js::num(o, L"icon").value_or(b.icon), 28.0, 64.0)); if (auto v = js::num(o, L"side"); v && *v >= 0 && *v <= 3) b.side = BarSide(int(*v)); b.gap = int(std::clamp(js::num(o, L"gap").value_or(b.gap), 2.0, 20.0)); if (auto g = js::str(o, L"glass"); g && (*g == "clar" || *g == "mat" || *g == "contrast")) b.glass = *g;
  read_ids(o, L"left", kBarIds, kBarItems, b.left); read_ids(o, L"right", kBarIds, kBarItems, b.right, &b.left);
  if (auto a = js::arr(o, L"pins")) { b.pins.clear(); for (auto const& v : *a) if (v.ValueType() == js::JsonValueType::Object) { auto q = v.GetObject(); Pin p; if (js::is(q, L"name", js::JsonValueType::String)) p.name = q.GetNamedString(L"name"); if (js::is(q, L"target", js::JsonValueType::String)) p.target = q.GetNamedString(L"target"); if (!p.target.empty() && b.pins.size() < 60) b.pins.push_back(std::move(p)); } }
}
static constexpr std::pair<const wchar_t*, std::string HelpSettings::*> kHelpText[] = {{L"person", &HelpSettings::person}, {L"place", &HelpSettings::place}, {L"address", &HelpSettings::address}, {L"contact", &HelpSettings::contact}, {L"phone", &HelpSettings::phone}, {L"topic", &HelpSettings::topic}, {L"server", &HelpSettings::server}, {L"chat", &HelpSettings::chat}, {L"chat_name", &HelpSettings::chat_name}, {L"hook", &HelpSettings::hook}};
static constexpr std::pair<const wchar_t*, bool HelpSettings::*> kHelpFlag[] = {{L"agreed", &HelpSettings::agreed}, {L"automatic", &HelpSettings::automatic}, {L"values", &HelpSettings::values}, {L"clear", &HelpSettings::clear}, {L"button", &HelpSettings::button}};
static JsonObject help_json(const HelpSettings& h) { JsonObject o; for (auto& [k, v] : kHelpText) o.Insert(k, js::s(h.*v)); for (auto& [k, v] : kHelpFlag) o.Insert(k, js::b(h.*v)); o.Insert(L"by", js::n(int(h.by))); o.Insert(L"wait", js::n(h.wait_min)); return o; }
static void read_help(const JsonObject& o, HelpSettings& h) { for (auto& [k, v] : kHelpText) if (auto x = js::str(o, k); x && x->size() <= 300) h.*v = *x; for (auto& [k, v] : kHelpFlag) h.*v = js::boolean(o, k).value_or(h.*v); if (auto b = js::num(o, L"by"); b && *b >= 0 && *b <= 3) h.by = HelpBy(int(*b)); h.wait_min = int(std::clamp(js::num(o, L"wait").value_or(h.wait_min), 2.0, 60.0)); }
static JsonObject notch_json(const NotchSettings& n) {
  JsonObject o; o.Insert(L"on", js::b(n.on)); o.Insert(L"hover", js::b(n.hover)); o.Insert(L"clipboard", js::b(n.clipboard)); o.Insert(L"wifi", js::b(n.wifi)); o.Insert(L"volume", js::b(n.volume)); o.Insert(L"battery", js::b(n.battery)); o.Insert(L"music", js::b(n.music)); o.Insert(L"clock", js::b(n.clock)); o.Insert(L"soon", js::b(n.soon)); o.Insert(L"over", js::n(int(n.over))); o.Insert(L"timer_min", js::n(n.timer_min)); o.Insert(L"tabs", ids(n.tabs, kTabIds)); return o;
}
static void read_notch(const JsonObject& o, NotchSettings& n) {
  auto f = [&](const wchar_t* k, bool& v) { v = js::boolean(o, k).value_or(v); }; f(L"on", n.on); f(L"hover", n.hover); f(L"clipboard", n.clipboard); f(L"wifi", n.wifi); f(L"volume", n.volume); f(L"battery", n.battery); f(L"music", n.music); f(L"clock", n.clock); f(L"soon", n.soon);
  if (auto v = js::num(o, L"over"); v && *v >= 0 && *v <= 2) n.over = NotchOver(int(*v)); n.timer_min = int(std::clamp(js::num(o, L"timer_min").value_or(n.timer_min), 5.0, 120.0)); auto was = n.tabs; read_ids(o, L"tabs", kTabIds, kNotchTabs, n.tabs); if (n.tabs.empty()) n.tabs = was;
}
std::string default_assistant(bool en) { return en ? "Assistant" : "Asistent"; }
std::vector<std::string> default_stars(bool en) { if (en) return {"glucose", "snack", "clean hands", "water", "movement"}; return {"glicemia", "gustarea", "mâini curate", "apă", "mișcare"}; }
bool group_address(const std::string& u) { return u.size() > 12 && u.size() < 500 && u.starts_with("https://") && u.find_first_of(" \"<>\\^`{|}\t\r\n") == u.npos && u.find('@') == u.npos; }
bool local_address(const std::string& u) {
  size_t i = u.starts_with("http://") ? 7 : u.starts_with("https://") ? 8 : 0; if (!i) return false; auto host = u.substr(i, u.find_first_of("/?#", i) - i); if (host.find('@') != host.npos) return false;
  if (host.starts_with("[")) return host.starts_with("[::1]") && (host.size() == 5 || host[5] == ':'); host = host.substr(0, host.find(':')); return host == "127.0.0.1" || host == "localhost";
}
static constexpr std::pair<const wchar_t*, bool FxSettings::*> kFx[] = {{L"on", &FxSettings::on}, {L"snow", &FxSettings::snow}, {L"lights", &FxSettings::lights}, {L"santa", &FxSettings::santa}, {L"hats", &FxSettings::hats}, {L"caps", &FxSettings::caps}, {L"battery", &FxSettings::battery}, {L"holidays", &FxSettings::holidays}, {L"santa_left", &FxSettings::santa_left}, {L"song", &FxSettings::song}, {L"bell", &FxSettings::bell}, {L"calm", &FxSettings::calm}};
static bool known_layout(const std::string& s) { return s.empty() || s == "spatial" || s == "copii" || s == "jucatori"; }
static JsonObject game_json(const GameSettings& g) { JsonObject o; o.Insert(L"strip", js::b(g.strip)); o.Insert(L"stats", js::b(g.stats)); o.Insert(L"pause_min", js::n(g.pause_min)); o.Insert(L"corner", js::n(g.corner)); JsonArray a; for (auto& p : g.games) { JsonObject q; q.Insert(L"name", js::JsonValue::CreateStringValue(p.name)); q.Insert(L"target", js::JsonValue::CreateStringValue(p.target)); a.Append(q); } o.Insert(L"games", a); return o; }
static void read_game(const JsonObject& o, GameSettings& g) { g.strip = js::boolean(o, L"strip").value_or(g.strip); g.stats = js::boolean(o, L"stats").value_or(g.stats); if (auto v = js::num(o, L"pause_min"); v && *v >= 0 && *v <= 240) g.pause_min = int(*v); if (auto v = js::num(o, L"corner"); v && *v >= 0 && *v <= 2) g.corner = int(*v); if (auto a = js::arr(o, L"games")) for (auto const& x : *a) if (x.ValueType() == js::JsonValueType::Object && g.games.size() < 12) { auto q = x.GetObject(); Pin p; if (js::is(q, L"name", js::JsonValueType::String)) p.name = q.GetNamedString(L"name"); if (js::is(q, L"target", js::JsonValueType::String)) p.target = q.GetNamedString(L"target"); if (!p.target.empty()) g.games.push_back(std::move(p)); } }
static JsonObject kids_json(const KidSettings& k) { JsonObject o; o.Insert(L"snack", js::n(k.snack)); o.Insert(L"adult", js::s(k.adult)); o.Insert(L"phone", js::s(k.phone)); JsonArray a; for (auto& x : k.stars) a.Append(js::s(x)); o.Insert(L"stars", a); return o; }
static void read_kids(const JsonObject& o, KidSettings& k) { if (auto v = js::num(o, L"snack"); v && *v >= -1 && *v < 1440) k.snack = int(*v); k.adult = js::str(o, L"adult").value_or("").substr(0, 60); k.phone = js::str(o, L"phone").value_or("").substr(0, 30); if (auto a = js::arr(o, L"stars")) { std::vector<std::string> v; for (auto const& x : *a) if (x.ValueType() == js::JsonValueType::String && v.size() < size_t(kStars)) v.push_back(winrt::to_string(x.GetString()).substr(0, 60)); if (v.size() == size_t(kStars)) k.stars = std::move(v); } }
static bool known_icons(const std::string& s) { for (auto k : {"sticla", "neon", "simplu", "cristal", "hud", "nuanta", "animale", "cuburi", "bomboane", "led", "pixeli", "arcade"}) if (s == k) return true; return false; }
static const char* kHudIds[kHudKeys] = {"none", "settings", "music", "files", "launcher", "control", "messages", "assistant", "alarms", "today", "sound", "lock", "themes", "windows", "program", "groups", "help", "browser", "tips"};
static const char *kPlaceIds[] = {"theme", "right", "left", "sides", "bottom"}, *kOrderIds[] = {"groups", "name", "windows"}; static constexpr std::pair<const wchar_t*, bool DeskSettings::*> kDesk[] = {{L"on", &DeskSettings::on}, {L"hide", &DeskSettings::hide}, {L"names", &DeskSettings::names}, {L"one_click", &DeskSettings::one_click}, {L"button", &DeskSettings::button}, {L"menu", &DeskSettings::menu}};
static JsonObject desk_json(const DeskSettings& d) { JsonObject o; for (auto& [k, v] : kDesk) o.Insert(k, js::b(d.*v)); o.Insert(L"place", js::s(kPlaceIds[int(d.place)])); o.Insert(L"order", js::s(kOrderIds[int(d.order)])); o.Insert(L"icon", js::n(d.icon)); o.Insert(L"pill_x", js::n(d.pill_x)); o.Insert(L"pill_y", js::n(d.pill_y)); return o; }
static void read_desk(const JsonObject& o, DeskSettings& d) {
  for (auto& [k, v] : kDesk) d.*v = js::boolean(o, k).value_or(d.*v); auto p = js::str(o, L"place").value_or(""), r = js::str(o, L"order").value_or(""); for (int i = 0; i < 5; ++i) if (p == kPlaceIds[i]) d.place = DeskPlace(i); for (int i = 0; i < 3; ++i) if (r == kOrderIds[i]) d.order = DeskOrder(i); auto num = [&](const wchar_t* k, int& v, int lo, int hi) { if (auto n = js::num(o, k); n && *n >= lo && *n <= hi) v = int(*n); }; num(L"icon", d.icon, 32, 72); num(L"pill_x", d.pill_x, -1, 30000); num(L"pill_y", d.pill_y, -1, 30000);
}
static JsonObject hud_json(const HudSettings& h) { JsonObject o; o.Insert(L"spin", js::b(h.spin)); o.Insert(L"button", js::b(h.button)); JsonArray a; for (auto& s : h.slots) { JsonObject q; q.Insert(L"key", js::s(kHudIds[int(s.key)])); if (s.key == HudKey::Program) { q.Insert(L"name", js::JsonValue::CreateStringValue(s.name)); q.Insert(L"target", js::JsonValue::CreateStringValue(s.target)); } a.Append(q); } o.Insert(L"slots", a); return o; }
static void read_hud(const JsonObject& o, HudSettings& h) {
  h.spin = js::boolean(o, L"spin").value_or(h.spin); h.button = js::boolean(o, L"button").value_or(h.button); auto a = js::arr(o, L"slots"); if (!a) return; std::vector<HudSlot> v; for (auto const& x : *a) { HudSlot s; if (x.ValueType() == js::JsonValueType::Object) { auto q = x.GetObject(); auto id = js::str(q, L"key").value_or(""); for (int i = 0; i < kHudKeys; ++i) if (id == kHudIds[i]) s.key = HudKey(i); if (s.key == HudKey::Program) { if (js::is(q, L"name", js::JsonValueType::String)) s.name = q.GetNamedString(L"name"); if (js::is(q, L"target", js::JsonValueType::String)) s.target = q.GetNamedString(L"target"); if (s.target.empty()) s = {}; } } if (v.size() < kHudSlots) v.push_back(std::move(s)); }
  v.resize(kHudSlots); h.slots = std::move(v);
}
static constexpr const char* kThemeIds[] = {"sticla", "spatial", "craciun", "flori", "jungla", "copii", "jucatori"};
static constexpr std::pair<const wchar_t*, bool LookSettings::*> kLook[] = {{L"backdrop", &LookSettings::backdrop}, {L"tiles", &LookSettings::tiles}, {L"joined", &LookSettings::joined}, {L"space", &LookSettings::space}, {L"recent", &LookSettings::recent}, {L"name", &LookSettings::name}};
static std::string to_json(const Settings& s) {
  JsonObject o; o.Insert(L"version", js::n(s.version)); o.Insert(L"therapy", js::n(int(s.therapy))); o.Insert(L"mmol", js::b(s.mmol)); o.Insert(L"target_lo", js::n(s.target_lo)); o.Insert(L"target_hi", js::n(s.target_hi));
  JsonObject a; a.Insert(L"volume", js::n(s.alarms.volume)); a.Insert(L"very_low", rule(s.alarms.very_low)); a.Insert(L"low", rule(s.alarms.low)); a.Insert(L"high", rule(s.alarms.high)); a.Insert(L"very_high", rule(s.alarms.very_high)); a.Insert(L"no_data", rule(s.alarms.no_data)); a.Insert(L"falling", rule(s.alarms.falling)); a.Insert(L"rising", rule(s.alarms.rising)); a.Insert(L"force", js::n(s.alarms.force)); a.Insert(L"phone_rings", js::b(s.alarms.phone_rings)); a.Insert(L"low_carbs", js::n(s.low_carbs));
  o.Insert(L"alarms", a); o.Insert(L"hide_stale_warning", js::b(s.hide_stale_warning)); o.Insert(L"ns_url", js::s(s.ns_url)); { JsonObject p; p.Insert(L"on", js::b(s.phone.on)); p.Insert(L"first", js::b(s.phone.first)); p.Insert(L"address", js::s(s.phone.address)); p.Insert(L"app", js::n(s.phone.app)); o.Insert(L"phone", p); } o.Insert(L"theme", js::s(s.theme)); o.Insert(L"side_was", js::n(s.side_was)); o.Insert(L"setup_done", js::b(s.setup_done)); o.Insert(L"setup_step", js::n(s.setup_step)); o.Insert(L"terms", js::n(s.terms)); o.Insert(L"link_button", js::b(s.link_button)); o.Insert(L"widgets", widgets_json(s.widgets));
  o.Insert(L"bar", bar_json(s.bar)); o.Insert(L"notch", notch_json(s.notch)); JsonObject x; x.Insert(L"on", js::b(s.assistant.on)); x.Insert(L"name", js::s(s.assistant.name)); x.Insert(L"iris", js::b(s.assistant.iris)); x.Insert(L"momo", js::b(s.assistant.momo)); { JsonObject tp; tp.Insert(L"on", js::b(s.tips.on)); tp.Insert(L"which", js::n(s.tips.which)); tp.Insert(L"water", js::n(s.tips.water_h)); tp.Insert(L"sit", js::n(s.tips.sit_min)); tp.Insert(L"from", js::n(s.tips.from)); tp.Insert(L"to", js::n(s.tips.to)); o.Insert(L"tips", tp); } { JsonObject w; w.Insert(L"on", js::b(s.news.on)); w.Insert(L"asked", js::b(s.news.asked)); w.Insert(L"next", js::n(double(s.news.next_ms))); o.Insert(L"news", w); } x.Insert(L"url", js::s(s.assistant.url)); x.Insert(L"by", js::n(int(s.assistant.by))); x.Insert(L"kind", js::n(int(s.assistant.kind))); x.Insert(L"api", js::s(s.assistant.api)); x.Insert(L"model", js::s(s.assistant.model)); x.Insert(L"small", js::b(s.assistant.narrow_window)); o.Insert(L"assistant", x);
  JsonObject f; for (auto& [k, v] : kFx) f.Insert(k, js::b(s.fx.*v)); f.Insert(L"amount", js::n(s.fx.amount)); f.Insert(L"volume", js::n(s.fx.volume)); f.Insert(L"times", js::n(s.fx.times)); f.Insert(L"bell_at", js::n(s.fx.bell_at)); o.Insert(L"fx", f); JsonObject k; for (auto& [n, v] : kLook) k.Insert(n, js::b(s.look.*v)); { JsonObject pc; for (auto& [id, v] : s.look.pictures) pc.Insert(winrt::to_hstring(id), js::s(v)); k.Insert(L"pictures", pc); } k.Insert(L"icons", js::s(s.look.icons)); JsonObject tn; for (auto& [id, c] : s.look.tints) tn.Insert(winrt::to_hstring(id), js::s(c)); k.Insert(L"tints", tn); o.Insert(L"look", k); o.Insert(L"layout", js::s(s.layout)); { JsonObject kp; for (auto& [n, v] : s.kept) kp.Insert(winrt::to_hstring(n.empty() ? "main" : n), widgets_json(v)); o.Insert(L"kept", kp); JsonArray mf; mf.Append(js::n(s.made_w)); mf.Append(js::n(s.made_h)); o.Insert(L"made_for", mf); JsonObject sc; for (auto& [n, m] : s.screens) { JsonObject q; for (auto& [id, r] : m) { JsonArray xy; for (int v : {r.x, r.y, r.w, r.h}) xy.Append(js::n(v)); q.Insert(winrt::to_hstring(id), xy); } sc.Insert(winrt::to_hstring(n), q); } o.Insert(L"screens", sc); } o.Insert(L"game", game_json(s.game)); o.Insert(L"kids", kids_json(s.kids)); o.Insert(L"help", help_json(s.help)); { JsonArray g; for (auto& w : s.groups) { JsonObject q; q.Insert(L"name", js::s(w.name)); q.Insert(L"link", js::s(w.link)); g.Append(q); } o.Insert(L"groups", g); o.Insert(L"groups_button", js::b(s.groups_button)); } o.Insert(L"hud_ready", js::b(s.hud_ready)); o.Insert(L"panels_ready", js::b(s.panels_ready)); o.Insert(L"hud", hud_json(s.hud)); o.Insert(L"desk", desk_json(s.desk)); o.Insert(L"windows_mode", js::b(s.windows)); JsonObject tp; tp.Insert(L"on", js::b(s.top.on)); tp.Insert(L"glucose", js::b(s.top.glucose)); tp.Insert(L"menus", js::b(s.top.menus)); tp.Insert(L"status", js::b(s.top.status)); tp.Insert(L"clock", js::b(s.top.clock)); tp.Insert(L"along", js::b(s.top.along)); tp.Insert(L"power", js::b(s.top.power)); o.Insert(L"top", tp); JsonObject ot; ot.Insert(L"dots", js::b(s.others.dots)); ot.Insert(L"tint", js::b(s.others.tint)); ot.Insert(L"cursor", js::b(s.others.cursor)); ot.Insert(L"switcher", js::b(s.others.switcher)); ot.Insert(L"quiet", js::b(s.others.quiet)); o.Insert(L"others", ot); 
  return js::text(o);
}
static std::optional<Settings> from_json(const std::string& t) {
  auto o = js::object(t); if (!o || !js::num(*o, L"version")) return {};
  Settings s; const AlarmConfig def;
  if (auto v = js::num(*o, L"therapy"); v && *v >= 0 && *v <= 2) s.therapy = Therapy(int(*v));
  s.mmol = js::boolean(*o, L"mmol").value_or(false);
  int lo = int(js::num(*o, L"target_lo").value_or(70)), hi = int(js::num(*o, L"target_hi").value_or(180)); if (lo >= 50 && hi <= 350 && lo + 20 <= hi) { s.target_lo = lo; s.target_hi = hi; }
  if (auto a = js::obj(*o, L"alarms")) {
    auto& c = s.alarms; c.volume = float(std::clamp(js::num(*a, L"volume").value_or(def.volume), 0.1, 1.0));
    read_rule(*a, L"very_low", c.very_low, 40, 100, 15); read_rule(*a, L"low", c.low, 50, 130, 60); read_rule(*a, L"high", c.high, 120, 400, 240); read_rule(*a, L"very_high", c.very_high, 150, 500, 240); read_rule(*a, L"no_data", c.no_data, 15, 60, 120); read_rule(*a, L"falling", c.falling, 1, 10, 60); read_rule(*a, L"rising", c.rising, 1, 10, 120); c.force = int(std::clamp(js::num(*a, L"force").value_or(1), 0.0, 2.0)); c.phone_rings = js::boolean(*a, L"phone_rings").value_or(false); if (int g = int(js::num(*a, L"low_carbs").value_or(0)); g >= 3 && g <= 30) s.low_carbs = g;
    if (!(c.very_low.threshold < c.low.threshold && c.low.threshold < c.high.threshold && c.high.threshold < c.very_high.threshold)) { c.very_low.threshold = 54; c.low.threshold = 70; c.high.threshold = 250; c.very_high.threshold = 300; }
  }
  s.hide_stale_warning = js::boolean(*o, L"hide_stale_warning").value_or(false); s.ns_url = js::str(*o, L"ns_url").value_or(""); if (auto p = js::obj(*o, L"phone")) s.phone = {js::boolean(*p, L"on").value_or(false), js::boolean(*p, L"first").value_or(false), js::str(*p, L"address").value_or("").substr(0, 60), int(std::clamp(js::num(*p, L"app").value_or(-1), -1.0, 3.0))}; s.theme = js::str(*o, L"theme").value_or("sticla"); if (s.theme == "holo") s.theme = "spatial";  // tema veche a fost înlocuită
  s.side_was = int(js::num(*o, L"side_was").value_or(-1)); if (s.side_was < -1 || s.side_was > 3) s.side_was = -1; s.setup_done = js::boolean(*o, L"setup_done").value_or(false); s.setup_step = int(std::clamp(js::num(*o, L"setup_step").value_or(0), 0.0, 20.0)); s.link_button = js::boolean(*o, L"link_button").value_or(true); s.terms = int(std::clamp(js::num(*o, L"terms").value_or(0), 0.0, 1000.0));
  if (auto w = js::arr(*o, L"widgets")) s.widgets = read_widgets(*w);
  bool fresh = false; if (s.widgets.empty()) s.widgets = default_layout(s.therapy); if (auto y = js::str(*o, L"layout")) { s.layout = known_layout(*y) ? *y : ""; if (auto k = js::obj(*o, L"kept")) for (auto n : {"main", "spatial", "copii", "jucatori"}) if (auto w = js::arr(*k, winrt::to_hstring(n).c_str())) if (auto v = read_widgets(*w); !v.empty()) s.kept[std::string(n) == "main" ? "" : n] = std::move(v); } 
  if (js::str(*o, L"layout").value_or("") == "holo" || js::boolean(*o, L"holo_layout").value_or(false)) {  // aranjarea lui Holo nu mai are temă; revine cea a omului, iar Spațial își face panourile la pornire
    s.layout.clear(); s.widgets.clear(); if (auto i = s.kept.find(""); i != s.kept.end()) { s.widgets = std::move(i->second); s.kept.erase(i); } else if (auto w = js::arr(*o, L"other")) s.widgets = read_widgets(*w); if (s.widgets.empty()) { s.widgets = default_layout(s.therapy); fresh = true; } } if (auto g = js::obj(*o, L"game")) read_game(*g, s.game); if (auto g = js::obj(*o, L"kids")) read_kids(*g, s.kids); if (auto g = js::obj(*o, L"help")) read_help(*g, s.help); if (auto a = js::arr(*o, L"groups")) { s.groups.clear(); for (auto const& v : *a) if (v.ValueType() == js::JsonValueType::Object && s.groups.size() < kMaxGroups) { GroupLink g{js::str(v.GetObject(), L"name").value_or(""), js::str(v.GetObject(), L"link").value_or("")}; if (!g.name.empty() && group_address(g.link)) s.groups.push_back(std::move(g)); } } s.groups_button = js::boolean(*o, L"groups_button").value_or(true); s.hud_ready = js::boolean(*o, L"hud_ready").value_or(false); s.panels_ready = js::boolean(*o, L"panels_ready").value_or(false); if (fresh) s.hud_ready = s.panels_ready = false; if (auto h = js::obj(*o, L"hud")) read_hud(*h, s.hud); if (auto h = js::obj(*o, L"desk")) read_desk(*h, s.desk); s.windows = js::boolean(*o, L"windows_mode").value_or(false); if (auto h = js::obj(*o, L"others")) { auto f = [&](const wchar_t* k, bool& v) { v = js::boolean(*h, k).value_or(v); }; f(L"dots", s.others.dots); f(L"tint", s.others.tint); f(L"cursor", s.others.cursor); f(L"switcher", s.others.switcher); f(L"quiet", s.others.quiet); } if (auto h = js::obj(*o, L"top")) { auto f = [&](const wchar_t* k, bool& v) { v = js::boolean(*h, k).value_or(v); }; f(L"on", s.top.on); f(L"power", s.top.power); f(L"glucose", s.top.glucose); f(L"menus", s.top.menus); f(L"status", s.top.status); f(L"clock", s.top.clock); f(L"along", s.top.along); }
  if (auto b = js::obj(*o, L"bar")) read_bar(*b, s.bar); if (auto n = js::obj(*o, L"notch")) read_notch(*n, s.notch);
  auto ints = [](js::JsonArray const& a) { std::vector<int> v; for (auto const& x : a) if (x.ValueType() == js::JsonValueType::Number && std::abs(x.GetNumber()) < 40000) v.push_back(int(x.GetNumber())); return v; }; if (auto a = js::arr(*o, L"made_for")) if (auto v = ints(*a); v.size() == 2 && v[0] >= 0 && v[1] >= 0) { s.made_w = v[0]; s.made_h = v[1]; } if (auto sc = js::obj(*o, L"screens")) for (auto const& kv : *sc) if (kv.Value().ValueType() == js::JsonValueType::Object && s.screens.size() < 7) for (auto const& r : kv.Value().GetObject()) if (r.Value().ValueType() == js::JsonValueType::Array) if (auto v = ints(r.Value().GetArray()); v.size() == 4 && v[2] > 0 && v[3] > 0) s.screens[winrt::to_string(kv.Key())][winrt::to_string(r.Key())] = {v[0], v[1], v[2], v[3]};
  if (auto w = js::obj(*o, L"news")) s.news = {js::boolean(*w, L"on").value_or(false), js::boolean(*w, L"asked").value_or(false), int64_t(std::clamp(js::num(*w, L"next").value_or(0), 0.0, 9e15))};
  if (auto tp = js::obj(*o, L"tips")) { auto in = [&](const wchar_t* k, int& v, int lo, int hi) { if (auto n = js::num(*tp, k); n && *n >= lo && *n <= hi) v = int(*n); }; s.tips.on = js::boolean(*tp, L"on").value_or(false); int w = 0; in(L"which", w, 0, (1 << kTips) - 1); s.tips.which = unsigned(w); in(L"water", s.tips.water_h, 1, 4); in(L"sit", s.tips.sit_min, 30, 90); in(L"from", s.tips.from, 6, 12); in(L"to", s.tips.to, 17, 23); }
  if (auto x = js::obj(*o, L"assistant")) { s.assistant.iris = js::boolean(*x, L"iris").value_or(true); s.assistant.momo = js::boolean(*x, L"momo").value_or(true); s.assistant.on = js::boolean(*x, L"on").value_or(true); s.assistant.name = js::str(*x, L"name").value_or(s.assistant.name); if (auto u = js::str(*x, L"url"); u && local_address(*u)) s.assistant.url = *u; if (auto b = js::num(*x, L"by"); b && *b >= 0 && *b <= 5) s.assistant.by = AskBy(int(*b)); if (auto b = js::num(*x, L"kind"); b && *b == 1) s.assistant.kind = ApiKind::Anthropic; if (auto u = js::str(*x, L"api"); u && u->size() < 300) s.assistant.api = *u; if (auto u = js::str(*x, L"model"); u && u->size() < 120) s.assistant.model = *u; s.assistant.narrow_window = js::boolean(*x, L"small").value_or(true); }
  if (auto f = js::obj(*o, L"fx")) { for (auto& [k, v] : kFx) s.fx.*v = js::boolean(*f, k).value_or(s.fx.*v); if (auto a = js::num(*f, L"amount"); a && *a >= 0 && *a <= 2) s.fx.amount = int(*a); s.fx.volume = float(std::clamp(js::num(*f, L"volume").value_or(s.fx.volume), 0.0, 1.0)); if (auto n = js::num(*f, L"times"); n && (*n == 0 || *n == 1 || *n == 3)) s.fx.times = int(*n); if (auto n = js::num(*f, L"bell_at"); n && *n >= 0 && *n <= 1) s.fx.bell_at = float(*n); if (!f->HasKey(L"song")) s.fx.battery = true; /* fișier dinainte de colind: ninge și pe baterie, cum e acum de la început */ }
  if (auto k = js::obj(*o, L"look")) { for (auto& [n, v] : kLook) s.look.*v = js::boolean(*k, n).value_or(s.look.*v); if (auto pc = js::obj(*k, L"pictures")) { for (auto id : kThemeIds) if (auto p = js::str(*pc, winrt::to_hstring(id).c_str()); p && !p->empty() && p->size() < 24) s.look.pictures[id] = *p; }
    else if (!s.look.backdrop) for (auto id : kThemeIds) s.look.pictures[id] = "windows"; else if (auto p = js::str(*k, L"picture"); p && !p->empty() && *p != "holo" && p->size() < 24) s.look.pictures[s.theme] = *p;  // înainte era unul pentru toate: rămâne la tema în care e omul
    s.look.backdrop = true; if (auto p = js::str(*k, L"icons"); p && known_icons(*p)) s.look.icons = *p; if (auto tn = js::obj(*k, L"tints")) for (auto id : kThemeIds) if (auto c = js::str(*tn, winrt::to_hstring(id).c_str()); c && c->size() < 12) if (auto p = palette_id(palette_from(*c)); !p.empty()) s.look.tints[id] = p; }
  if (*js::num(*o, L"version") < 2) { s.look.icons.clear(); s.look.tiles = true; s.desk.on = false; }  // iconițele le dă tema, iar biroul rămâne curat
  if (*js::num(*o, L"version") < 3) { auto& l = s.bar.left; auto& r = s.bar.right; auto has = [&](BarItem i) { return std::find(l.begin(), l.end(), i) != l.end() || std::find(r.begin(), r.end(), i) != r.end(); }; if (s.therapy != Therapy::None && has(BarItem::Iob) && !has(BarItem::LastDose)) l.insert(std::find(l.begin(), l.end(), BarItem::SensorAge), BarItem::LastDose); }  // toate cifrele de diabet, în bara fiecărei teme
  if (*js::num(*o, L"version") < 4) s.assistant.name = default_assistant(speak_english());  // numele îl pune omul, dacă vrea altul
  if (*js::num(*o, L"version") < 5 && s.bar.hide == BarHide::Smart) s.bar.hide = BarHide::Always;  // barele apar cu mouse-ul și pleacă odată cu el
  { bool en = speak_english(); if (s.assistant.name.empty() || s.assistant.name == default_assistant(!en)) s.assistant.name = default_assistant(en); if (s.kids.stars == default_stars(!en)) s.kids.stars = default_stars(en); }
  return s;
}
static std::string slurp(const fs::path& p) { std::ifstream f(p, std::ios::binary); std::stringstream s; s << f.rdbuf(); return s.str(); }
static std::vector<fs::path> copies(const fs::path& dir) { std::vector<fs::path> v; std::error_code e; for (auto& f : fs::directory_iterator(dir / "copii", e)) v.push_back(f.path()); std::sort(v.begin(), v.end()); return v; }

Settings load_settings(const fs::path& dir) {
  if (auto s = from_json(slurp(dir / "settings.json"))) return *s;
  auto c = copies(dir);
  for (auto it = c.rbegin(); it != c.rend(); ++it) if (auto s = from_json(slurp(*it))) return *s;
  Settings s; s.widgets = default_layout(s.therapy); return s;
}
bool save_settings(const fs::path& dir, const Settings& s) {
  std::error_code e; fs::create_directories(dir / "copii", e);
  auto t = to_json(s); auto tmp = dir / "settings.tmp", dst = dir / "settings.json";
  HANDLE h = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr); if (h == INVALID_HANDLE_VALUE) return false;
  DWORD n = 0; bool ok = WriteFile(h, t.data(), DWORD(t.size()), &n, nullptr) && n == t.size() && FlushFileBuffers(h); CloseHandle(h);
  if (!ok) return false;
  if (!ReplaceFileW(dst.c_str(), tmp.c_str(), nullptr, 0, nullptr, nullptr) && !MoveFileExW(tmp.c_str(), dst.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) return false;
  FILETIME ft; GetSystemTimePreciseAsFileTime(&ft); uint64_t k = (uint64_t(ft.dwHighDateTime) << 32) | ft.dwLowDateTime;
  while (fs::exists(dir / "copii" / std::format("{:020}.json", k))) ++k;
  fs::copy_file(dst, dir / "copii" / std::format("{:020}.json", k), e);
  auto c = copies(dir); for (size_t i = 0; i + 10 < c.size(); ++i) fs::remove(c[i], e);
  return true;
}
std::string export_layout(const Settings& s) { JsonObject o; o.Insert(L"widgets", widgets_json(s.widgets)); return js::text(o); }
bool import_layout(Settings& s, const std::string& t) {
  auto o = js::object(t); if (!o) return false; auto a = js::arr(*o, L"widgets"); if (!a) return false;
  auto w = read_widgets(*a); if (w.empty()) return false; s.widgets = std::move(w); return true;
}
bool needs_confirm(const Settings& a, const Settings& b) {
  return (a.alarms.very_low.on && !b.alarms.very_low.on) || (a.alarms.very_low.sound && !b.alarms.very_low.sound) || (!a.hide_stale_warning && b.hide_stale_warning);
}
Settings as_windows(const Settings& s) { auto w = s; w.widgets.clear(); w.kept.clear(); w.layout.clear(); w.bar.on = w.notch.on = w.top.on = w.fx.on = w.look.backdrop = w.look.name = w.look.space = w.desk.on = w.desk.hide = w.desk.button = w.desk.menu = false; w.others = {false, false, false, false, false}; w.hud.slots.assign(kHudSlots, {}); return w; }
