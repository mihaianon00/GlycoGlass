// SPDX-License-Identifier: GPL-3.0-only
#include "guard/http.h"
#include "core/json.h"
#include <windows.h>
#include <winhttp.h>
#include <atomic>
bool this_laptop(std::string_view host) { return host == "localhost" || host == "127.0.0.1"; }
static bool local(std::string_view host) { return this_laptop(host); }
bool safe_address(const std::string& u) { auto low = u; for (auto& c : low) if (c >= 'A' && c <= 'Z') c = char(c + 32); if (low.starts_with("https://")) return low.size() > 11 && low.find_first_of(" \"<>@") == low.npos; if (!low.starts_with("http://")) return false; auto host = low.substr(7); return this_laptop(host.substr(0, host.find_first_of(":/"))); }
struct Http { HINTERNET h = nullptr; Http(HINTERNET x) : h(x) {} ~Http() { if (h) WinHttpCloseHandle(h); } Http(const Http&) = delete; operator HINTERNET() const { return h; } };
// O cerere în curs. Ceasul e al nostru: limitele din WinHTTP nu sunt respectate exact.
struct Op { HANDLE step = CreateEventW(nullptr, FALSE, FALSE, nullptr), closed = CreateEventW(nullptr, TRUE, FALSE, nullptr); std::atomic<bool> failed{false}; std::atomic<DWORD> got{0}; ~Op() { CloseHandle(step); CloseHandle(closed); } };
static void CALLBACK on_http(HINTERNET, DWORD_PTR ctx, DWORD what, void*, DWORD len) {
  auto* o = reinterpret_cast<Op*>(ctx); if (!o) return;
  switch (what) {
    case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR: o->failed = true; SetEvent(o->step); break;
    case WINHTTP_CALLBACK_STATUS_READ_COMPLETE: o->got = len; SetEvent(o->step); break;
    case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE: case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE: SetEvent(o->step); break;
    case WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING: SetEvent(o->closed); break;
  }
}
// Căutarea automată a unui proxy poate ține multe secunde. Încercăm întâi direct; dacă nu merge, data viitoare prin proxy.
static std::atomic<bool> g_proxy{false}; void http_other_way() { g_proxy = !g_proxy; }
static HINTERNET session(bool proxy) {
  auto open = [](DWORD kind) { auto h = WinHttpOpen(L"GlycoGlass", kind, nullptr, nullptr, WINHTTP_FLAG_ASYNC); WinHttpSetStatusCallback(h, on_http, WINHTTP_CALLBACK_FLAG_ALL_COMPLETIONS | WINHTTP_CALLBACK_FLAG_HANDLES, 0); DWORD gz = WINHTTP_DECOMPRESSION_FLAG_ALL; WinHttpSetOption(h, WINHTTP_OPTION_DECOMPRESSION, &gz, sizeof gz); return h; };
  if (proxy) { static HINTERNET s = open(WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY); return s; }
  static HINTERNET d = open(WINHTTP_ACCESS_TYPE_NO_PROXY); return d;
}
Reply http_send(const wchar_t* verb, const std::string& url, const std::string& header, const std::string& data, int tmo) {
  Reply r; auto w = std::wstring(winrt::to_hstring(url)); URL_COMPONENTS u{sizeof u}; u.dwHostNameLength = u.dwUrlPathLength = u.dwExtraInfoLength = DWORD(-1);
  if (!WinHttpCrackUrl(w.c_str(), 0, 0, &u)) return {-1, {}};
  auto end = GetTickCount64() + tmo;
  std::wstring host(u.lpszHostName, u.dwHostNameLength); auto plain = winrt::to_string(host); bool proxy = g_proxy && !local(plain) && !near_host(plain);  // telefonul e lângă noi: nu trecem prin niciun intermediar
  if (u.nScheme != INTERNET_SCHEME_HTTPS && !local(plain) && !near_host(plain)) return {-1, {}};  // fără criptare numai cu laptopul acesta și cu aparatele din casă
  Http c = WinHttpConnect(session(proxy), host.c_str(), u.nPort, 0); if (!c) return r;
  std::wstring path(u.lpszUrlPath, u.dwUrlPathLength + u.dwExtraInfoLength);
  Op op; char b[16384];  // trăiesc până după „closed”, fiindcă Windows poate scrie în ele
  HINTERNET q = WinHttpOpenRequest(c, verb, path.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, u.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0); if (!q) return r;
  DWORD_PTR ctx = DWORD_PTR(&op); WinHttpSetOption(q, WINHTTP_OPTION_CONTEXT_VALUE, &ctx, sizeof ctx);
  DWORD never = WINHTTP_OPTION_REDIRECT_POLICY_NEVER; WinHttpSetOption(q, WINHTTP_OPTION_REDIRECT_POLICY, &never, sizeof never);  // cheia nu pleacă spre alt server
  DWORD off = WINHTTP_DISABLE_COOKIES | WINHTTP_DISABLE_AUTHENTICATION; WinHttpSetOption(q, WINHTTP_OPTION_DISABLE_FEATURE, &off, sizeof off);
  auto hw = std::wstring(winrt::to_hstring(header));
  auto wait = [&](BOOL started) { auto now = GetTickCount64(); return started && now < end && WaitForSingleObject(op.step, DWORD(end - now)) == WAIT_OBJECT_0 && !op.failed; };
  auto run = [&] {
    if (!wait(WinHttpSendRequest(q, hw.empty() ? nullptr : hw.c_str(), DWORD(-1), data.empty() ? nullptr : const_cast<char*>(data.data()), DWORD(data.size()), DWORD(data.size()), ctx)) || !wait(WinHttpReceiveResponse(q, nullptr))) return;
    DWORD code = 0, n = sizeof code; WinHttpQueryHeaders(q, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, nullptr, &code, &n, nullptr); std::string body; r.tick = GetTickCount64();
    SYSTEMTIME day{}; n = sizeof day; wchar_t age[24]{}; DWORD an = sizeof age - 2; bool kept = WinHttpQueryHeaders(q, WINHTTP_QUERY_CUSTOM, L"Age", age, &an, nullptr) && _wtoi(age) > 0;
    if (FILETIME f{}; !kept && WinHttpQueryHeaders(q, WINHTTP_QUERY_DATE | WINHTTP_QUERY_FLAG_SYSTEMTIME, nullptr, &day, &n, nullptr) && SystemTimeToFileTime(&day, &f)) r.date_ms = int64_t((uint64_t(f.dwHighDateTime) << 32 | f.dwLowDateTime) / 10'000) - 11'644'473'600'000;
    for (;;) { if (body.size() > 4'000'000 || !wait(WinHttpReadData(q, b, sizeof b, nullptr))) return; DWORD got = op.got; if (!got) break; body.append(b, got); }
    r.code = int(code); r.body = std::move(body);
  };
  run(); WinHttpCloseHandle(q); WaitForSingleObject(op.closed, INFINITE); return r;
}
