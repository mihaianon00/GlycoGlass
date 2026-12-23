// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "helpers.h"
#include "app/backdrop.h"
#include "app/first_run.h"
#include "app/hud_view.h"
#include "core/assistant.h"
#include "core/demo.h"
#include "core/help_note.h"
#include "core/protocol.h"
#include "core/runtime.h"
#include "core/season.h"
#include "guard/help_send.h"
#include "guard/nightscout.h"
#include "ui/palette.h"
#include <windows.h>
#include "core/json.h"
#include <fstream>
#include <map>
#include <random>
#include <sstream>
// Mii de date stricate la întâmplare (mereu aceleași), date fiecărui cititor. Nu contează ce răspunde; contează să nu cadă și să nu scoată valori imposibile.
static std::mt19937 dice(2026);
static size_t roll(size_t n) { return n ? dice() % n : 0; }
static std::string broken(std::string s) {
  static const char* odd[] = {"null", "-1", "1e999", "-1e308", "[]", "{}", "\"\"", "true", "99999999999999999999", "0", "\\u0000", "\xff\xfe", "\"\\ud800\"", "[[[[[[", "NaN", ",", ":", "\n"}; int n = 1 + int(roll(5));
  while (n--) { size_t at = roll(s.size() + 1); switch (roll(6)) { case 0: if (at < s.size()) s[at] = char(roll(256)); break; case 1: s.erase(at, roll(40)); break; case 2: s.insert(at, odd[roll(std::size(odd))]); break; case 3: s.resize(at); break; case 4: { auto e = s.find_first_of(",}]", at); auto b = s.find(':', at); if (b != s.npos && e != s.npos && e > b) s.replace(b + 1, e - b - 1, odd[roll(std::size(odd))]); break; } default: s.insert(at, s.substr(roll(s.size() + 1), roll(200))); } } return s;
}
static std::map<std::string, int> g_threw;  // ce cititor a aruncat și cu ce
template <class F> static void safe(const char* who, F f) { try { f(); } catch (const winrt::hresult_error& e) { ++g_threw[std::string(who) + " hr " + std::to_string(uint32_t(e.code()))]; } catch (const std::exception& e) { ++g_threw[std::string(who) + " " + e.what()]; } }
static void no_throws() { for (auto& [k, n] : g_threw) printf("  aruncă: %s, de %d ori\n", k.c_str(), n); CHECK(g_threw.empty()); g_threw.clear(); }
template <class F> static int many(int seconds, F f) { wchar_t x[8]; int more = GetEnvironmentVariableW(L"DL_FUZZ", x, 8) ? std::max(1, _wtoi(x)) : 1; auto end = GetTickCount64() + seconds * 1000ull * more; int n = 0; while (GetTickCount64() < end) { f(); ++n; } CHECK(n > 50); return n; }
TEST(fuzz_settings) {
  TmpDir d; Settings s; s.widgets = kids_layout(Therapy::Pens, {0, 28, 1536, 932}); s.bar.pins = {{L"a", L"b"}}; s.game.games = s.bar.pins; s.look.colors = "alese-30"; s.help.phone = "0722 111 222"; s.kids.stars = {"a", "b", "c", "d", "e"}; CHECK(save_settings(d.p, s)); std::ifstream i(d.p / L"settings.json", std::ios::binary); std::stringstream t; t << i.rdbuf(); auto good = t.str(); i.close(); int k = 0;
  int n = many(5, [&] { TmpDir q; std::ofstream(q.p / L"settings.json", std::ios::binary) << broken(good); Settings x; safe("load_settings", [&] { x = load_settings(q.p); }); CHECK(x.bar.icon > 0 && x.bar.icon < 400 && x.groups.size() <= kMaxGroups && x.help.wait_min > 0); for (auto& g : x.groups) CHECK(group_address(g.link)); for (auto& w : x.widgets) CHECK(w.rc.w > 0 && w.rc.h > 0 && w.rc.w < 20000 && w.rc.h < 20000); auto th = theme_of(x); safe("fit_layout", [&] { (void)wall_key(x, th.id); fit_layout(x, today(), {0, 28, 1536, 932}); }); safe("help_text", [&] { help_text({}, x, HelpWhy::Button, utc_now_ms()); }); if (++k % 40 == 0) { Canvas c(400, 300, .37f, th.font); Snapshot e; Look l; draw_hud(c, {0, 0, 1060, 730}, hud_items(x, e, l, utc_now_ms()), e, x, th, l, utc_now_ms(), true); } Settings y; safe("import_layout", [&] { import_layout(y, broken(good)); }); }); printf("  %d setări stricate\n", n); no_throws();
}
TEST(fuzz_messages) {
  int64_t now = utc_now_ms(); auto f = demo_fetch("steady", now, now - 86'400'000, now); Snapshot s; s.last24h = f.readings; s.extras = f.extras; auto good = encode(s), cmd = encode(Command{Command::ReloadSettings}); int ok = 0;
  int n = many(3, [&] { std::optional<Snapshot> x; safe("decode_snapshot", [&] { x = decode_snapshot(broken(good)); }); if (x) { ++ok; for (auto& r : x->last24h) CHECK(r.mgdl >= 0 && r.mgdl < 5000); } safe("decode_command", [&] { (void)decode_command(broken(cmd)); }); }); printf("  %d mesaje stricate, %d citite totuși\n", n, ok); no_throws();
}
TEST(fuzz_internet) {
  const std::string props = R"({"iob":{"iob":2.1,"bolusiob":1},"cob":{"cob":12},"basal":{"display":"0.8U"},"pump":{"data":{"reservoir":{"value":80}}},"sage":{"SAGE":{"treatmentDate":1798000000000,"found":true}},"cage":{"treatmentDate":1798000000000}})", dose = R"([{"insulin":4,"carbs":30,"created_at":"2026-12-23T08:00:00.000Z","mills":1798000000000},{"carbs":"12","created_at":"x"}])", gpt = R"({"choices":[{"message":{"role":"assistant","content":"<think>x</think>Bună"}}]})", claude = R"({"type":"message","stop_reason":"end_turn","content":[{"type":"text","text":"Bună"}]})";
  int n = many(3, [&] { Extras e; safe("parse_properties", [&] { e = parse_properties(broken(props)); }); safe("parse_carbs", [&] { parse_carbs(broken(dose), 1'798'000'100'000, e); }); safe("parse_last_dose", [&] { parse_last_dose(broken(dose), e); }); safe("read_reply", [&] { read_reply(ApiKind::OpenAi, 200, broken(gpt)); read_reply(ApiKind::Anthropic, 200, broken(claude)); }); Pasted a; safe("read_address", [&] { a = read_address(broken("Adresa https://site.exemplu.ro/?token=laptop-0123456789abcdef x")); }); CHECK(a.url.empty() || a.url.starts_with("https://") || a.url.starts_with("http://")); (void)phone_digits(broken("+40 722 111 222")); (void)palette_from(broken("alese-120")); (void)local_address(broken("http://localhost:80/x")); (void)group_address(broken("https://www.facebook.com/groups/1/")); Snapshot s; s.extras = e; s.last24h = {{1'798'000'000'000, 142, Trend::Flat}}; Settings q; safe("help_text", [&] { help_text(s, q, HelpWhy::Button, 1'798'000'100'000); }); }); printf("  %d răspunsuri stricate\n", n); no_throws();
}
