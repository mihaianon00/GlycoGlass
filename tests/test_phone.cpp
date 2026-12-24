// SPDX-License-Identifier: GPL-3.0-only
// Glicemia direct de la telefon: xDrip+, Glucy/Juggluco și GlucoDataHandler răspund la fel, pe portul 17580.
#include "check.h"
#include "helpers.h"
#include "core/protocol.h"
#include "core/settings.h"
#include "core/strings_ro.h"
#include "app/first_run.h"
#include "app/hud_view.h"
#include "app/pieces.h"
#include "app/space_pieces.h"
#include "app/top_bar.h"
#include <algorithm>
#include "guard/alarm_text.h"
#include "guard/engine.h"
#include "guard/http.h"
#include "guard/phone.h"
#include "core/runtime.h"
struct FakePhone {
  PROCESS_INFORMATION pi{}; int port = 0;
  explicit FakePhone(const wchar_t* kind) {
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE}; HANDLE r, w; CreatePipe(&r, &w, &sa, 0); SetHandleInformation(r, HANDLE_FLAG_INHERIT, 0); STARTUPINFOW si{sizeof si}; si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = w; si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    std::wstring c = std::wstring(L"python \"" SRC_DIR L"/tools/fake_nightscout.py\" --scenario ") + kind; if (CreateProcessW(nullptr, c.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) { CloseHandle(w); char b[32]{}; DWORD n = 0; ReadFile(r, b, 31, &n, nullptr); port = std::atoi(b); } else CloseHandle(w); CloseHandle(r); }
  ~FakePhone() { TerminateProcess(pi.hProcess, 0); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
  std::string at() const { return "127.0.0.1:" + std::to_string(port); }
  FetchResult ask(const char* key = "", int hours = 24) const { auto now = utc_now_ms(); return fetch_phone(at(), key, now - hours * 3'600'000ll, now, 4'000); }
};
TEST(phone_only_at_home) {
  for (auto h : {"192.168.44.1", "10.0.0.7", "172.16.0.2", "172.31.255.1", "169.254.10.10"}) CHECK(near_host(h)); for (auto h : {"8.8.8.8", "172.32.0.1", "192.169.1.1", "11.0.0.1", "192.168.1", "192.168.1.300", "telefon.exemplu.ro", "192.168.1.5.exemplu.ro", "", "1921681001"}) CHECK(!near_host(h));
  CHECK(phone_address("192.168.44.1") == "http" "://192.168.44.1:17580"); CHECK(phone_address(" http" "://192.168.1.20:17580/sgv.json?count=2 ") == "http" "://192.168.1.20:17580"); CHECK(phone_address("10.1.2.3:8080") == "http" "://10.1.2.3:8080"); for (auto x : {"", "site.exemplu.ro", "8.8.8.8", "192.168.1.5:99999", "192.168.1.5:abc", "192.168.1.5@8.8.8.8", "https" "://192.168.1.5.exemplu.ro/"}) CHECK(phone_address(x).empty());
  CHECK(http_get("http" "://exemplu.ro/a", "", 500).code == -1);  // fără criptare nu se poate vorbi cu internetul, nici din greșeală
}
TEST(phone_reads_like_a_watch) { FakePhone p(L"phone"); auto r = p.ask(); CHECK(r.status == FetchStatus::Ok && r.from == From::Phone); CHECK(r.readings.size() > 280 && r.readings.back().mgdl == 131); CHECK(r.server_ms && std::llabs(r.server_ms - laptop_now_ms()) < 5000); CHECK(r.extras.iob_u == 1.85 && r.extras.cob_g == 22.0); auto few = p.ask("", 1); CHECK(few.readings.size() >= 11 && few.readings.size() <= 13); }
TEST(phone_key) { FakePhone p(L"phone_key"); CHECK(p.ask().status == FetchStatus::Denied); CHECK(p.ask("gresit").status == FetchStatus::Denied); auto r = p.ask("cheie-de-test-123"); CHECK(r.status == FetchStatus::Ok && !r.readings.empty()); }
TEST(phone_says_nothing_yet) { FakePhone e(L"phone_error"), z(L"phone_zero"), other(L"html"); auto r = e.ask(); CHECK(r.status == FetchStatus::Ok && r.readings.empty()); r = z.ask(); CHECK(!r.readings.empty() && !r.extras.iob_u && !r.extras.cob_g);  // aplicațiile scriu 0 și când nu știu
  CHECK(other.ask().status == FetchStatus::BadResponse); auto now = utc_now_ms(); CHECK(fetch_phone("127.0.0.1:1", "", now - 1000, now, 1500).status == FetchStatus::Offline); CHECK(fetch_phone("exemplu.ro", "", 0, now, 500).status == FetchStatus::BadResponse); }
TEST(phone_doors_and_neighbours) { auto t = GetTickCount64(); CHECK(open_doors({}, 100).empty()); CHECK(open_doors({"8.8.8.8", "exemplu.ro"}, 200).empty()); CHECK(GetTickCount64() - t < 1000); for (auto& d : near_doors()) CHECK(near_host(d.host)); for (auto& h : neighbours()) CHECK(near_host(h)); }  // nu caută niciodată în afara casei
TEST(phone_pebble_broken) { for (auto x : {"", "[]", "{}", R"({"status":[],"bgs":[]})", R"({"status":[7],"bgs":["a"]})", R"({"status":[{"now":"ieri"}],"bgs":[{"iob":"necunoscut","cob":-4}]})"}) { FetchResult r; parse_pebble(x, r, 5); CHECK(!r.server_ms && !r.extras.iob_u && !r.extras.cob_g); } }
TEST(phone_same_value_on_two_ways) {  // măsurătoarea vine și din Nightscout, și din telefon, cu câteva secunde diferență: în istoric stă o dată
  TmpDir d; const int64_t T0 = 1'790'000'000'000; Engine e(Settings{}, History(d.p, T0), nullptr); FetchResult a; a.status = FetchStatus::Ok; a.mixed = true; for (int m = 30; m >= 0; m -= 5) a.readings.push_back({T0 - at(m), 120 + m, Trend::Flat}); e.begin_fetch(T0); e.finish_fetch(a, T0); auto b = a; b.from = From::Phone; for (auto& x : b.readings) x.t_ms += 7'000; b.readings.push_back({T0 + at(5), 110, Trend::Flat}); e.begin_fetch(T0 + at(5)); e.finish_fetch(b, T0 + at(5)); auto s = e.step(T0 + at(5)); CHECK(s.last24h.size() == 8); CHECK(s.last24h.back().mgdl == 110); CHECK(s.from == From::Phone); CHECK(s.delta == -10);
}
TEST(phone_words_when_it_is_away) { Settings set; set.widgets = default_layout(Therapy::Pens); Snapshot s; s.from = From::Phone; s.source = FetchStatus::Offline; s.alarm.kind = AlarmKind::NoData; s.alarm.stage = 1; CHECK(card_text(s, set, SoundResult::Playing, 1).detail.find(ro::kPhoneOffline) == 0); bool said = false; for (auto& w : set.widgets) said |= banner_text(w, s, set, {}).find(ro::kPhoneOffline) != std::wstring::npos; CHECK(said); auto d = decode_snapshot(encode(s)); CHECK(d && d->from == From::Phone); }
TEST(phone_settings_saved) { TmpDir d; Settings s; s.widgets = default_layout(Therapy::Pens); s.phone = {true, true, "http" "://192.168.44.1:17580"}; CHECK(save_settings(d.p, s)); CHECK(load_settings(d.p).phone == s.phone); CHECK(export_layout(s).find("192.168") == std::string::npos); }
// Ghidul: patru pași, pentru fiecare aplicație; împerecherea prin Bluetooth; căutarea și de ce nu a mers
struct Guide {
  Settings start, saved; std::string asked = "-", key; std::vector<PhoneGuide::Go> opened; int looks = 0, refreshed = 0; uint64_t pair = 0; std::optional<bool> same; std::unique_ptr<FirstRun> f;
  Guide() { start.terms = ro::kTerms; FirstRun::Deps d; d.save = [this](const Settings& x) { saved = x; }; d.save_key = [](const std::string&) { return true; }; d.has_key = [] { return false; }; d.test = [](std::string) {}; d.listen = [](float) {}; d.done = [](Settings) {}; d.refresh = [this] { ++refreshed; }; d.paste = [] { return std::string(); };
    d.phone.find = [this](std::string a) { asked = a; }; d.phone.save_key = [this](const std::string& k) { key = k; return true; }; d.phone.open = [this](PhoneGuide::Go g) { opened.push_back(g); }; d.phone.look = [this] { ++looks; }; d.phone.pair = [this](uint64_t a) { pair = a; }; d.phone.same = [this](bool y) { same = y; }; f = std::make_unique<FirstRun>(start, d, FirstRun::Source); f->by_phone(true); }
  void with(std::function<void(Ui&)> fn, const std::string& shot = {}) { Canvas c(int(kFirstW) * 2, int(kFirstH) * 2, 2, L"Segoe UI Variable Display"); c.fill({0, 0, kFirstW, kFirstH}, 0, 0x14202FFF); Ui u(c, find_theme("")); f->build(u);
    for (size_t i = 0; i < u.hots.size(); ++i) { auto& a = u.hots[i].r; CHECK(a.x >= 0 && a.y >= 0 && a.x + a.w <= kFirstW && a.y + a.h <= kFirstH); for (size_t k = i + 1; k < u.hots.size(); ++k) { auto& b = u.hots[k].r; bool hit = a.x < b.x + b.w - .5f && b.x < a.x + a.w - .5f && a.y < b.y + b.h - .5f && b.y < a.y + a.h - .5f; if (hit) printf("  se calca: %ls / %ls\n", u.hots[i].name.c_str(), u.hots[k].name.c_str()); CHECK(!hit); } } fn(u); wchar_t dir[300]; if (!shot.empty() && GetEnvironmentVariableW(L"DL_SHOTS", dir, 300)) save_png(std::filesystem::path(dir) / shot, c.pixels(), c.pw(), c.ph()); }
  bool press(const std::wstring& n) { bool ok = false; with([&](Ui& u) { ok = u.press(n); }); return ok; }
};
TEST(guide_every_app_has_its_steps) {
  for (int i = 0; i < 4; ++i) { Guide g; if (!i) { g.with([](Ui&) {}, "ghid-1-aplicatia.png"); CHECK(!g.press(ro::kNextStep)); } CHECK(g.press(std::wstring(ro::kPhoneApps[i]))); CHECK(g.f->guide().step() == PhoneGuide::Server && g.saved.phone.app == i); g.with([](Ui&) {}, "ghid-2-server-" + std::to_string(i) + ".png"); CHECK(g.press(ro::kNextStep)); CHECK(g.f->guide().step() == PhoneGuide::Road); }
  Canvas c(8, 8, 1, L"Segoe UI Variable Display"); for (auto& app : ro::kGuideServerSteps) for (auto* s : app) CHECK(c.measure(s, {13.5f, 0, 550}) < 2 * (700 - 236 - 14 - 34) * .97f); for (int r = 1; r < 4; ++r) for (auto* s : ro::kWaySteps[r]) CHECK(c.measure(s, {13.5f, 0, 550}) < 3 * (700 - 206 - 14 - 32 - 34) * .93f); CHECK(c.measure(ro::kWaySteps[0][2], {13, 0, 550}) < 3 * 258 * .90f); for (auto* s : ro::kWaySub) CHECK(c.measure(s, {11.8f, 0, 500}) < 206 - 52);  // încap în rândurile lor, în amândouă limbile
}
TEST(guide_roads) {
  Guide g; g.press(std::wstring(ro::kPhoneApps[1])); g.press(ro::kNextStep); g.with([](Ui&) {}, "ghid-3-bluetooth.png"); CHECK(g.press(ro::kWayName[1])); g.with([](Ui&) {}, "ghid-3-wifi.png"); CHECK(g.press(ro::kWayName[2])); g.with([](Ui&) {}, "ghid-3-hotspot.png"); CHECK(g.press(ro::kOpenWifi) && g.opened.back() == PhoneGuide::OpenWifi); CHECK(g.press(ro::kWayName[3])); g.with([](Ui&) {}, "ghid-3-cablu.png"); CHECK(g.press(ro::kWayName[0]));  /* Bluetooth e primul, ales din start */ auto& q = g.f->guide();
  CHECK(g.press(ro::kBtFind) && g.looks == 1); g.with([](Ui&) {}, "ghid-3-bt-caut.png"); q.seen({}, true); g.with([](Ui&) {}, "ghid-3-bt-nimic.png"); q.seen({}, false); g.with([](Ui&) {}); CHECK(g.press(ro::kBtFind) && g.looks == 2); q.seen({{77, L"Telefonul de probă"}, {78, L"Alt telefon cu un nume foarte, foarte lung"}, {79, L"Al treilea"}}, true); g.with([](Ui&) {}, "ghid-3-bt-lista.png"); CHECK(g.press(L"Telefonul de probă") && g.pair == 77);
  q.code(L"113744"); g.with([](Ui&) {}, "ghid-3-bt-cod.png"); CHECK(!g.same); CHECK(g.press(ro::kBtYes) && g.same == true); q.paired(BtResult::Paired, false); g.with([](Ui&) {}, "ghid-3-bt-fara-retea.png"); q.paired(BtResult::Paired, true); g.with([](Ui&) {}, "ghid-3-bt-gata.png"); CHECK(g.press(ro::kBtOpen) && g.opened.back() == PhoneGuide::OpenBluetooth); q.paired(BtResult::Refused, false); g.with([](Ui&) {}); q.code(L"000001"); CHECK(g.press(ro::kBtNo) && g.same == false);
}
TEST(guide_search_says_why) {
  Guide g; g.press(std::wstring(ro::kPhoneApps[3])); CHECK(g.press(ro::kGuideStep[3])); g.with([](Ui&) {}, "ghid-4-caut.png"); CHECK(g.press(ro::kFindPhone) && g.asked.empty()); auto& q = g.f->guide(); CHECK(q.busy()); auto shown = [&](const PhoneFound& f) { q.found(f); std::vector<uint32_t> px; Canvas c(int(kFirstW), int(kFirstH), 1, L"Segoe UI"); Ui u(c, find_theme("")); g.f->build(u); return c.pixels(); };
  PhoneFound none, shut, off, bad, other; shut.door = shut.shut = true; off.net = false; bad.address = other.address = "http" "://192.168.44.1:17580"; bad.result.status = FetchStatus::Denied; other.result.status = FetchStatus::BadResponse; std::vector<std::vector<uint32_t>> all; for (auto* f : {&none, &shut, &off, &bad, &other}) { all.push_back(shown(*f)); CHECK(!q.ok() && !g.saved.phone.on); } for (size_t i = 0; i < all.size(); ++i) for (size_t k = i + 1; k < all.size(); ++k) CHECK(all[i] != all[k]);  // fiecare pricină are vorba ei
  q.found(shut); g.with([](Ui&) {}, "ghid-4-inchis.png"); g.with([](Ui& u) { CHECK(u.type(ro::kPhoneAddress, "192.168.44.1")); }); CHECK(g.f->settings().phone.address == "http" "://192.168.44.1:17580"); g.with([](Ui& u) { CHECK(u.type(ro::kPhoneKey, "cheie-de-test-123")); }); CHECK(g.key == "cheie-de-test-123"); CHECK(g.press(ro::kFindPhone) && g.asked == "http" "://192.168.44.1:17580");
  PhoneFound ok; ok.address = g.asked; ok.result.status = FetchStatus::Ok; ok.result.from = From::Phone; ok.result.server_ms = utc_now_ms(); ok.result.readings = {{ok.result.server_ms - 60'000, 131, Trend::Flat}}; q.found(ok); CHECK(q.ok() && g.saved.phone.on && g.saved.phone.address == g.asked && g.saved.phone.app == 3); g.with([](Ui&) {}, "ghid-4-gata.png"); CHECK(g.press(ro::kContinue)); CHECK(g.f->step() == FirstRun::Numbers);
  Settings again = g.saved; again.setup_done = true; FirstRun::Deps d; d.save = [](const Settings&) {}; d.refresh = [] {}; d.has_key = [] { return false; }; d.phone.find = [](std::string) {}; FirstRun r(again, d, FirstRun::Source, true); CHECK(r.guide().step() == PhoneGuide::Find);  // legat deja: se deschide la ultimul pas, cu adresa
}
TEST(guide_connect_button_is_in_sight) { Settings s; s.widgets = hud_layout(Therapy::Pens, {0, 0, 1536, 912}); auto f = hud_foot(s, false); CHECK(f.link && f.count() == 4); RectF r{0, 0, kHudW, kHudH}; auto v = std::vector<HudItem>(kHudSlots); auto p = hud_pill(kHudLink, f); CHECK(hud_hit(r, p.x, p.y, v, f) == kHudLink); f = hud_foot(s, true); float last = -999; for (int k : {kHudDesk, kHudLink, kHudGroups, kHudHelp, kHudClose}) { auto q = hud_pill(k, f); CHECK(hud_hit(r, q.x, q.y, v, f) == k); CHECK(q.x - 84 > 0 && q.x + 84 < kHudW && q.x - last >= 172); last = q.x; }
  s.widgets = kids_layout(Therapy::Pens, {0, 0, 1536, 912}); CHECK(hud_foot(s, false).link); s.phone.on = true; CHECK(!hud_foot(s, false).link); s.link_button = false; CHECK(!hud_foot(s, false).link); auto k = space_keys(Settings{}); CHECK(std::count(k.begin(), k.end(), kHudLink) == 1); TmpDir d; Settings q; q.widgets = default_layout(Therapy::Pens); q.link_button = false; q.phone.app = 2; save_settings(d.p, q); auto z = load_settings(d.p); CHECK(!z.link_button && z.phone.app == 2);
  Snapshot n; Live l; l.snap = &n; l.now = 1'790'000'000'000; Settings top; auto has = [&] { for (auto& i : top_items(l, top, find_theme(""), L"", 1536, kNotchRoom)) if (i.kind == TopItem::Link) return i.color == find_theme("").high ? 2 : 1; return 0; }; CHECK(has() == 2); n.last24h = {{l.now - 60'000, 120, Trend::Flat}}; CHECK(has() == 1); top.link_button = false; CHECK(has() == 0); }
TEST(phone_real_one) {  // numai când cineva are telefonul lângă el și cere anume: DL_TELEFON=1; nu scrie nicio glicemie
  wchar_t d[8]; if (!GetEnvironmentVariableW(L"DL_TELEFON", d, 8)) SKIP(); static const char* w[] = {"Bluetooth", "cablu", "Wi-Fi"}; auto doors = near_doors(); for (auto& q : doors) { auto now = utc_now_ms(); auto r = fetch_phone(q.host, "", now - 24 * 3'600'000ll, now, 6'000); printf("  %s: stare %d, %zu citiri, ora telefonului difera cu %lld s, insulina activa %s\n", w[int(q.way)], int(r.status), r.readings.size(), r.server_ms ? (long long)((r.server_ms - now) / 1000) : -1, r.extras.iob_u ? "da" : "nu"); }
  auto t = GetTickCount64(); auto f = find_phone("", true); printf("  cautare: %s in %llu ms, usa %d, inchis %d\n", f.address.empty() ? "negasit" : "gasit", GetTickCount64() - t, f.door, f.shut); bool radio = false; auto b = bt_look(false, &radio); printf("  Bluetooth pornit %d, telefoane cunoscute %zu, imperecheate %d\n", radio, b.size(), int(std::count_if(b.begin(), b.end(), [](auto& x) { return x.paired; }))); CHECK(!f.address.empty()); }
#include "guard/two_ways.h"
TEST(phone_and_site_together) {
  TwoWays w; const int64_t T = 1'790'000'000'000; int64_t now = T; uint64_t tick = 1'000'000; int site_calls = 0, phone_calls = 0; int64_t site_age = 1, phone_age = 1; bool site_up = true, phone_up = true;
  auto res = [&](From f, bool up, int64_t age) { FetchResult r; r.from = f; if (!up) return r; r.status = FetchStatus::Ok; r.readings = {{now - age * kMinute, f == From::Phone ? 90 : 120, Trend::Flat}}; return r; };
  auto read = [&](bool first = false) { return w.read(first, tick, [&] { return now; }, [&] { ++site_calls; return res(From::Nightscout, site_up, site_age); }, [&] { ++phone_calls; return res(From::Phone, phone_up, phone_age); }); };
  auto r = read(); CHECK(r.from == From::Nightscout && r.mixed && phone_calls == 0);  // cât merge primul, al doilea nu e deranjat
  site_up = false; r = read(); CHECK(r.from == From::Phone && site_calls == 2 && phone_calls == 1); tick += 30'000; r = read(); CHECK(r.from == From::Phone && site_calls == 2);  // internet căzut: telefonul merge primul, fără așteptare
  tick += 6 * 60'000; site_up = true; r = read(); CHECK(r.from == From::Nightscout);  // după cinci minute încearcă din nou, și rămâne acolo
  site_age = 14; phone_age = 2; r = read(); CHECK(r.from == From::Phone && r.readings.back().mgdl == 90); tick += 6 * 60'000; site_age = 12; phone_age = 25; r = read(); CHECK(r.from == From::Nightscout);  // rămâne cea mai nouă
  site_up = phone_up = false; tick += 6 * 60'000; r = read(); CHECK(r.status == FetchStatus::Offline && r.from == From::Nightscout); site_up = phone_up = true; phone_age = 1; site_age = 1; r = read(true); CHECK(r.from == From::Phone);  // omul a cerut întâi telefonul
  Extras s; s.sensor_ms = T; s.iob_u = 5; s.reservoir_u = 80; w.site_extras(s); Extras p; p.iob_u = 1.2; auto e = w.merged(p); CHECK(e.sensor_ms == T && e.iob_u == 1.2 && !e.reservoir_u); CHECK(!w.merged({}).iob_u);  // insulina activă veche nu rămâne pe ecran
}
