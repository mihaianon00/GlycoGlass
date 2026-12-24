// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/news_card.h"
#include "core/format_ro.h"
#include "core/language.h"
#include "core/news.h"
#include "core/strings_ro.h"
#include "guard/http.h"
#include <windows.h>
#include <fstream>
#include <sstream>
namespace fs = std::filesystem;
static const char kBody[] = R"(**GlycoGlass 0.9.12** pentru Windows\r\n\r\n**Nou în 0.9.12**\r\n- **Alarme în trepte.** Vezi [ghidul](https://x.ro/a).\r\n- A doua `noutate`\r\n- A treia\r\n- A patra\r\n\r\n**Nou în 0.9.1**\r\n- Veche\r\n\r\n---\r\n\r\n**English.** **New in 0.9.12:** alarms in steps; a second thing. **New in 0.9.1:** old.)";
static std::string reply(const std::string& tag, const std::string& body = kBody, const char* extra = "") { return "{\"tag_name\":\"" + tag + "\",\"html_url\":\"https://rau.ro\"," + extra + "\"body\":\"" + body + "\"}"; }
TEST(news_which_is_newer) {
  CHECK(newer("0.9.9", "0.9.8")); CHECK(newer("0.9.10", "0.9.9")); CHECK(newer("0.10", "0.9.99")); CHECK(newer("1.0", "0.9.9")); CHECK(newer("0.9.1", "0.9")); CHECK(!newer("0.9", "0.9.0")); CHECK(!newer("0.9.8", "0.9.8")); CHECK(!newer("0.9.7", "0.9.8"));
  for (auto bad : {"", "abc", "1.", ".1", "1..2", "9.9.9-beta", "1.2.3.4.5", "99999999999", "1 2"}) CHECK(!newer(bad, "0.9.8")); }
TEST(news_reads_the_answer) {
  auto r = read_release(reply("v0.9.12"), false); CHECK(r && r->version == "0.9.12"); if (!r) return; CHECK(r->points.size() == 3); CHECK(r->points[0] == L"Alarme în trepte. Vezi ghidul."); CHECK(r->points[1] == L"A doua noutate"); auto e = read_release(reply("0.9.12"), true); CHECK(e && e->points.size() == 2 && e->points[0] == L"Alarms in steps" && e->points[1] == L"A second thing");
  for (auto& bad : {std::string(), std::string("nu e json"), std::string("[]"), std::string("{}"), std::string("{\"tag_name\":7}"), reply("ultima"), reply("v0.9.12", "x", "\"draft\":true,"), reply("v0.9.12", "x", "\"prerelease\":true,")}) CHECK(!read_release(bad, false));
  auto n = read_release(reply("v0.9.12", "fără listă"), false); CHECK(n && n->points.empty()); auto big = read_release(reply("v0.9.12", "**Nou în 0.9.12**\\n- " + std::string(5000, 'a') + "\\u0007\\u202e"), false); CHECK(big && big->points.size() == 1 && big->points[0].size() <= 171 && big->points[0].back() == L'…'); }
TEST(news_once_a_day_and_only_with_consent) {
  constexpr int64_t h = 3'600'000, now = 1'798'000'000'000; NewsSettings n; CHECK(!n.on && !n.asked); CHECK(!news_due(n, now)); n.on = true; CHECK(!news_due(n, now)); n.asked = true; CHECK(news_due(n, now)); n.next_ms = now + 24 * h; CHECK(!news_due(n, now)); CHECK(!news_due(n, now + 23 * h)); CHECK(news_due(n, now + 24 * h)); n.next_ms = now + 400 * 24 * h; CHECK(news_due(n, now)); }  // ceas mutat înapoi: nu așteptăm un an
TEST(news_settings_are_kept) { TmpDir d; Settings s; CHECK(!load_settings(d.p).news.on && !load_settings(d.p).news.asked); s.news = {true, true, 1'798'000'000'000}; CHECK(save_settings(d.p, s)); CHECK(load_settings(d.p).news == s.news); }
TEST(news_version_is_the_same_everywhere) {  // numărul scris în programe și cel cu care comparăm
  std::string v = kVersion; for (auto f : {L"app/version.rc", L"guard/version.rc", L"setup/setup.rc"}) { std::ifstream i(fs::path(SRC_DIR) / L"src" / f, std::ios::binary); std::stringstream s; s << i.rdbuf(); auto t = s.str(); CHECK(t.find("\"FileVersion\", \"" + v + "\\0\"") != t.npos); CHECK(t.find("\"ProductVersion\", \"" + v + "\\0\"") != t.npos); auto c = v; for (auto& x : c) if (x == '.') x = ','; while (std::count(c.begin(), c.end(), ',') < 3) c += ",0"; CHECK(t.find("FILEVERSION " + c) != t.npos); } }
TEST(news_addresses_are_ours) { for (std::string u : {std::string(kNewsAsk), std::string(kNewsPage), std::string(kNewsFile)}) { CHECK(safe_address(u)); CHECK(u.find("mihaianon00/GlycoGlass/releases/") != u.npos && u.find('?') == u.npos); } }  // nimic luat din răspuns, nimic despre om în adresă
TEST(news_card) {
  auto shot = [](Canvas& c, const std::string& n) { wchar_t d[300]; if (GetEnvironmentVariableW(L"DL_SHOTS", d, 300)) save_png(fs::path(d) / (n + ".png"), c.pixels(), c.pw(), c.ph()); }; int get = 0, more = 0, later = 0, yes = 0, no = 0, set = 0; NewsActions a{[&] { ++get; }, [&] { ++more; }, [&] { ++later; }, [&] { ++yes; }, [&] { ++no; }, [&] { ++set; }};
  Release full{"0.9.12", {std::wstring(170, L'm'), L"Reparat: după ce minimizai fereastra „Fișiere”, nu se mai vedea când o deschideai din bara de jos.", L"Instalatorul închide și ferestrele „Fișiere” rămase deschise."}}, small{"0.10", {}};
  for (auto id : {"sticla", "spatial", "craciun", "flori", "jungla", "copii", "jucatori"}) { auto t = find_theme(id); int k = 0; for (const Release* r : {static_cast<const Release*>(nullptr), static_cast<const Release*>(&full), static_cast<const Release*>(&small)}) {
    float H = news_height(r, t); CHECK(H >= 130 && H <= 420); Canvas c(int(kNewsW * 2), int(H * 2), 2, t.font); c.fill({0, 0, kNewsW, H}, 18, t.bright ? 0xF7E8F2FF : 0x14202FFF); Ui u(c, t); build_news(u, r, a);
    for (size_t i = 0; i < u.hots.size(); ++i) { auto& q = u.hots[i].r; CHECK(q.x >= 0 && q.x + q.w <= kNewsW && q.y >= 0 && q.y + q.h <= H); for (size_t j = i + 1; j < u.hots.size(); ++j) { auto& w = u.hots[j].r; CHECK(!(q.x < w.x + w.w - .5f && w.x < q.x + q.w - .5f && q.y < w.y + w.h - .5f && w.y < q.y + q.h - .5f)); } }
    if (!r) { CHECK(u.press(ro::kNewsYes)); CHECK(u.press(ro::kNewsNo)); } else { CHECK(u.press(ro::kNewsGet)); CHECK(u.press(ro::kNewsMore)); CHECK(u.press(ro::kLater)); CHECK(u.press(ro::kNewsHead)); } shot(c, std::string("versiune-") + id + "-" + std::to_string(k++)); } } CHECK(get == 14 && more == 14 && later == 14 && set == 14 && yes == 7 && no == 7); }
TEST(news_real_answer) {  // numai cerut: întreabă chiar GitHub
  wchar_t d[8]; if (!GetEnvironmentVariableW(L"DL_GITHUB", d, 8)) SKIP(); auto q = http_get(kNewsAsk, "", 15'000); std::printf("  cod %d, %zu octeți\n", q.code, q.body.size()); CHECK(q.code == 200); for (bool en : {false, true}) { auto r = read_release(q.body, en); CHECK(r && !r->points.empty()); if (r) { std::printf("  %s, mai nouă ca %s: %d\n", r->version.c_str(), kVersion, newer(r->version, kVersion)); for (auto& p : r->points) std::printf("  - %s\n", narrow(p).c_str()); } } }
