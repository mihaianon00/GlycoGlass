// SPDX-License-Identifier: GPL-3.0-only
#include "check.h"
#include "guard/nightscout.h"
#include "guard/secrets.h"
#include <windows.h>
#include <chrono>
struct FakeServer {
  PROCESS_INFORMATION pi{}; int port = 0;
  FakeServer() {
    SECURITY_ATTRIBUTES sa{sizeof sa, nullptr, TRUE}; HANDLE r, w; CreatePipe(&r, &w, &sa, 0); SetHandleInformation(r, HANDLE_FLAG_INHERIT, 0);
    STARTUPINFOW si{sizeof si}; si.dwFlags = STARTF_USESTDHANDLES; si.hStdOutput = w; si.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    std::wstring c = L"python \"" SRC_DIR L"/tools/fake_nightscout.py\"";
    if (CreateProcessW(nullptr, c.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, nullptr, &si, &pi)) {
      CloseHandle(w); char b[32]{}; DWORD n = 0; ReadFile(r, b, 31, &n, nullptr); port = std::atoi(b); } else CloseHandle(w);
    CloseHandle(r);
  }
  ~FakeServer() { TerminateProcess(pi.hProcess, 0); CloseHandle(pi.hProcess); CloseHandle(pi.hThread); }
  std::string url(const char* s) { return "http://127.0.0.1:" + std::to_string(port) + "/" + s; }
};
static FakeServer& srv() { static FakeServer s; return s; }
static FetchResult get(const char* s, const char* key = "", int tmo = 10'000) { return fetch(srv().url(s), key, 0, tmo); }
TEST(ns_steady) {
  auto r = get("steady"); CHECK(r.status == FetchStatus::Ok); CHECK(r.readings.size() == 288); CHECK(r.extras.iob_u == 2.1); CHECK(r.extras.cob_g == 18.0); CHECK(r.extras.basal_uh == 0.85); CHECK(r.extras.reservoir_u == 86.4);
  CHECK(r.extras.last_dose_u == 4.0); CHECK(r.extras.sensor_ms && r.extras.cannula_ms && r.extras.insulin_ms);
  int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count();
  CHECK(r.extras.last_dose_ms && std::abs(now - 7'200'000 - *r.extras.last_dose_ms) < 5000);
}
TEST(ns_falling) { auto r = get("falling"); CHECK(r.status == FetchStatus::Ok && !r.readings.empty() && r.readings.back().mgdl == 82); }
TEST(ns_very_low) { auto r = get("very_low"); CHECK(r.status == FetchStatus::Ok && !r.readings.empty() && r.readings.back().mgdl == 49); }
TEST(ns_old) { CHECK(get("old").status == FetchStatus::Ok); }
TEST(ns_one_minute) { auto r = get("one_minute"); CHECK(r.status == FetchStatus::Ok && r.readings.size() == 300); }
TEST(ns_denied) { CHECK(get("denied", "gresit").status == FetchStatus::Denied); CHECK(get("denied").status == FetchStatus::Denied); }
TEST(ns_wrong_secret_public) { auto r = get("wrong_secret_public", "gresit"); CHECK(r.status == FetchStatus::SecretRejected); CHECK(!r.readings.empty()); }
TEST(ns_html) { CHECK(get("html").status == FetchStatus::BadResponse); }
TEST(ns_no_extras) { auto r = get("no_extras"); CHECK(r.status == FetchStatus::Ok); CHECK(!r.extras.iob_u); CHECK(!r.readings.empty()); }
TEST(ns_hang) { srv(); auto t = GetTickCount64(); CHECK(get("hang", "", 600).status == FetchStatus::Offline); auto d = GetTickCount64() - t; std::printf("  hang: %llu ms\n", d); CHECK(d < 2500); }
TEST(ns_no_redirect) { CHECK(get("redirect", "cheie-de-test-123").status == FetchStatus::BadResponse); }
TEST(ns_no_server) { CHECK(fetch("http://localhost:1", "", 0, 3000).status == FetchStatus::Offline); CHECK(fetch("", "", 0).status != FetchStatus::Ok); }
TEST(ns_auth_kinds) {
  auto v = [](const char* k) { auto r = get("echo", k); return r.readings.empty() ? 0 : r.readings[0].mgdl; };
  CHECK(v("cheie-de-test-123") == 100); CHECK(v("laptop-0123456789abcdef") == 101); CHECK(v("") == 102);
}
TEST(ns_normalize) {
  CHECK(normalize_url(" site.ro/?token=a ") == "https://site.ro"); CHECK(normalize_url("https://site.ro/") == "https://site.ro"); CHECK(normalize_url("http://site.ro") == "https://site.ro");
  CHECK(normalize_url("http://localhost:1337/") == "http://localhost:1337"); CHECK(normalize_url("http://localhost.rau.ro") == "https://localhost.rau.ro"); CHECK(normalize_url("https://site.ro/ns/") == "https://site.ro/ns"); CHECK(normalize_url("  ").empty());
}
TEST(ns_extras_missing_or_broken) { CHECK(parse_properties("{}") == Extras{}); CHECK(parse_properties("x") == Extras{}); CHECK(!parse_properties(R"({"iob":{},"sage":{"Sensor Start":{"found":false,"treatmentDate":5}}})").sensor_ms); Extras e; parse_last_dose("[]", e); CHECK(!e.last_dose_u); }
TEST(secret_round_trip) { auto s = L"test-automat"; CHECK(save_secret("cheie-de-test-123", s)); CHECK(load_secret(s) == "cheie-de-test-123"); delete_secret(s); CHECK(!load_secret(s)); }
