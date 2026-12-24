// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/data_panel.h"
#include "core/strings_ro.h"
#include "core/format_ro.h"
#include "guard/engine.h"
#include "ui/panel.h"
#include <windows.h>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
namespace fs = std::filesystem;
static void put(const fs::path& p, const char* t = "x") { fs::create_directories(p.parent_path()); std::ofstream(p, std::ios::binary) << t; }
static std::string read(const fs::path& p) { std::ifstream i(p, std::ios::binary); std::stringstream s; s << i.rdbuf(); return s.str(); }
template <class F> static void sources(F f) { for (auto d : {L"core", L"ui", L"guard", L"app", L"setup"}) for (auto& x : fs::directory_iterator(fs::path(SRC_DIR) / L"src" / d)) if (auto e = x.path().extension(); e == ".cpp" || e == ".h") f(x.path().filename().string(), read(x.path())); }
TEST(my_data_wipes_only_ours) {
  TmpDir d; for (auto& f : data_files()) if (std::wstring n = f.name; n.find(L'.') == n.npos) put(d.p / n / L"a.txt"); else put(d.p / n); put(d.p / L"poza-mea.jpg"); CHECK(data_size(d.p, DataKind::Glucose).files == 2); TmpDir c; CHECK(copy_data(d.p, c.p / L"copie")); CHECK(fs::exists(c.p / L"copie" / L"settings.json") && fs::exists(c.p / L"copie" / L"istoric" / L"a.txt") && !fs::exists(c.p / L"copie" / L"fundal"));
  CHECK(wipe_data(d.p, true) == 0); CHECK(fs::exists(d.p / L"fundal") && !fs::exists(d.p / L"settings.json")); CHECK(wipe_data(d.p) == 0); CHECK(!fs::exists(d.p / L"fundal") && fs::exists(d.p / L"poza-mea.jpg")); fs::remove(d.p / L"poza-mea.jpg"); wipe_data(d.p); CHECK(!fs::exists(d.p)); }
TEST(my_data_knows_every_file) {  // un fișier nou scris de program trebuie trecut și în „Datele mele”
  std::set<std::string> known; for (auto& f : data_files()) known.insert(narrow(f.name)); known.insert("istoric-demo"); std::regex r(R"re(\b(?:dir|d|root|base|dir_)\s*/\s*L?"([^"]+)")re"); sources([&](const std::string& n, const std::string& t) { known.insert({"app.exe", "guard.exe"}); /* programele, nu datele */ for (std::sregex_iterator i(t.begin(), t.end(), r), e; i != e; ++i) { bool ok = known.count((*i)[1]) > 0; if (!ok) printf("  %s scrie „%s”, care nu e în my_data.cpp\n", n.c_str(), (*i)[1].str().c_str()); CHECK(ok); } }); }
TEST(my_data_nothing_hidden_leaves) {  // toate locurile din cod care pot ajunge pe internet, spuse pe nume; altul în plus face proba să cadă
  std::set<std::string> talk{"http.cpp", "http.h", "nightscout.cpp", "help_send.cpp", "main.cpp", "dock.cpp", "phone.cpp"}, hosts{"localhost", "127.0.0.1", "ntfy.sh", "api.telegram.org", "api.anthropic.com", "duck.ai", "www.google.com", "www.facebook.com", "play.google.com", "apps.apple.com", "api.github.com", "github.com", "exemplu.ro"}; std::regex call(R"(\b(http_send|http_get|WinHttp\w+|Internet(Open|Read)\w*|URLDownload\w*|WSAStartup|HttpClient)\s*\()"), url(R"(https?://([A-Za-z0-9.-]+))");
  sources([&](const std::string& n, const std::string& t) { if (std::regex_search(t, call) && !talk.count(n)) { printf("  legătură nouă cu internetul în %s\n", n.c_str()); CHECK(false); } for (std::sregex_iterator i(t.begin(), t.end(), url), e; i != e; ++i) { bool ok = hosts.count((*i)[1]) > 0; if (!ok) printf("  adresă nouă în %s: %s\n", n.c_str(), (*i)[1].str().c_str()); CHECK(ok); } }); }
TEST(my_data_forget_history) { TmpDir d; Settings s; Engine e(s, History(d.p / L"istoric"), nullptr); int64_t now = 1'798'000'000'000; FetchResult r; r.status = FetchStatus::Ok; r.readings = {{now - 60'000, 142, Trend::Flat}}; e.begin_fetch(now); e.finish_fetch(r, now); CHECK(!e.step(now).last24h.empty()); CHECK(!fs::is_empty(d.p / L"istoric")); e.apply({Command::ForgetHistory}, now); CHECK(fs::is_empty(d.p / L"istoric")); CHECK(e.step(now + 1000).last24h.empty()); CHECK(e.begin_fetch(now + 1000).has_value()); }
TEST(my_data_page) {
  auto shot = [](const char* n, Canvas& c) { wchar_t q[300]; auto p = c.pixels(); if (GetEnvironmentVariableW(L"DL_SHOTS", q, 300)) save_png(fs::path(q) / n, p, c.pw(), c.ph()); }; int copies = 0, all = 0, hist = 0; DataView v; v.refresh = [] {}; v.copy = [&] { ++copies; }; v.forget_all = [&] { ++all; }; v.forget_history = [&] { ++hist; }; v.close = [] {}; v.size[0].bytes = 640'000; v.size[1].bytes = 48'000; v.size[2].bytes = 9'000; v.size[3].bytes = 23'000'000; v.keys[0] = true; Settings s; s.ns_url = "https://site.exemplu.ro"; s.help.agreed = true; s.help.by = HelpBy::Ntfy; s.help.topic = "glyco-abcdefghjkmnpqrs"; s.assistant.by = AskBy::Google;
  auto with = [&](const char* theme, const char* name, auto f) { auto t = find_theme(theme); Canvas c(int(kDataW * 2), int(kDataH * 2), 2, t.font); c.fill({0, 0, kDataW, kDataH}, 0, t.bright ? 0xF3E4ECFF : 0x14202FFF); Ui u(c, t); build_data(u, s, v); for (auto& h : u.hots) CHECK(h.r.x >= 0 && h.r.x + h.r.w <= kDataW && h.r.y + h.r.h <= kDataH); f(u); if (name) shot(name, c); };
  with("", "date-1.png", [&](Ui& u) { CHECK(u.press(ro::kDataCopy)); CHECK(u.press(ro::kWipeAll)); }); CHECK(copies == 1 && all == 0 && v.asking == 2); with("flori", "date-2.png", [&](Ui& u) { CHECK(u.press(ro::kCancel)); }); CHECK(v.asking == 0); with("", nullptr, [&](Ui& u) { CHECK(u.press(ro::kWipeHistory)); }); with("", nullptr, [&](Ui& u) { CHECK(u.press(ro::kWipeYes)); }); CHECK(hist == 1 && all == 0);
  auto line = [&](size_t i) { return what_leaves(s)[i].second; }; CHECK(line(0).find(L"site.exemplu.ro") != std::wstring::npos); CHECK(line(1).find(L"ntfy.sh") != std::wstring::npos); s.help.agreed = false; CHECK(line(1) == ro::kLeaveHelpNone); CHECK(line(3) == ro::kLeaveNewsOff); s.news.on = true; CHECK(line(3) == ro::kLeaveNewsOn); s.phone.on = true; with("", "date-3.png", [](Ui&) {}); s.phone.on = false; s.ns_url.clear(); CHECK(line(0) == ro::kLeaveNsNone); }
