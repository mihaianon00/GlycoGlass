// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
// Cereri web cu ceas propriu. Fără cookie-uri, fără redirecționări: o cheie nu pleacă niciodată spre alt server.
struct Reply { int code = 0; std::string body; };  // 0 = nu s-a putut ajunge la server; -1 = adresa nu e bună
Reply http_send(const wchar_t* verb, const std::string& url, const std::string& headers, const std::string& body, int timeout_ms);
inline Reply http_get(const std::string& url, const std::string& header, int tmo) { return http_send(L"GET", url, header, {}, tmo); }
void http_other_way();  // data viitoare: direct în loc de proxy, sau invers
bool this_laptop(std::string_view host);
bool safe_address(const std::string& url);  // https oriunde; http numai pe laptopul acesta
