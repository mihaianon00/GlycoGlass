// SPDX-License-Identifier: GPL-3.0-only
#include "app/notices.h"
#include "app/bar_view.h"
#include "core/format_ro.h"
#include "core/strings_ro.h"
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.UI.Notifications.Management.h>
#include <winrt/Windows.UI.Notifications.h>
#include <algorithm>
using namespace winrt::Windows::UI::Notifications; using Management::UserNotificationListener; using Management::UserNotificationListenerAccessStatus;
static void mta() { try { winrt::init_apartment(winrt::apartment_type::multi_threaded); } catch (winrt::hresult_error const&) {} }
static std::wstring one_line(std::wstring s, size_t most) { for (auto& c : s) if (c < 32) c = L' '; if (s.size() > most) { s.resize(most); s += L"…"; } return s; }
std::optional<Notices> read_notices() {
  mta(); try {
    auto l = UserNotificationListener::Current(); if (l.GetAccessStatus() != UserNotificationListenerAccessStatus::Allowed) return {}; Notices v; for (auto const& n : l.GetNotificationsAsync(NotificationKinds::Toast).get()) {
      Notice r; try { r.id = n.Id(); r.ms = std::chrono::duration_cast<std::chrono::milliseconds>(winrt::clock::to_sys(n.CreationTime()).time_since_epoch()).count(); auto b = n.Notification().Visual().GetBinding(KnownNotificationBindings::ToastGeneric()); if (!b) continue; auto t = b.GetTextElements(); if (t.Size() > 0) r.title = one_line(std::wstring(t.GetAt(0).Text()), 80); if (t.Size() > 1) r.text = one_line(std::wstring(t.GetAt(1).Text()), 160); } catch (winrt::hresult_error const&) { continue; }
      try { auto a = n.AppInfo(); r.aumid = a.AppUserModelId(); r.app = a.DisplayInfo().DisplayName(); } catch (winrt::hresult_error const&) {}  // Windows spune numele numai pentru programele din magazin
      if (!r.title.empty() || !r.text.empty()) v.push_back(std::move(r)); }
    std::stable_sort(v.begin(), v.end(), [](auto& a, auto& b) { return a.ms > b.ms; }); if (v.size() > kMostNotices) v.resize(kMostNotices); return v;
  } catch (winrt::hresult_error const&) { return {}; }
}
void drop_notices(const std::vector<uint32_t>& ids) { mta(); try { auto l = UserNotificationListener::Current(); for (auto i : ids) try { l.RemoveNotification(i); } catch (winrt::hresult_error const&) {} } catch (winrt::hresult_error const&) {} }
std::string pack_notices(const std::optional<Notices>& v) { if (!v) return "nu\n"; std::string r = "da\n"; auto clean = [](std::wstring s) { for (auto& c : s) if (c < 32) c = L' '; return narrow(s); }; for (auto& n : *v) r += std::to_string(n.id) + "\t" + std::to_string(n.ms) + "\t" + clean(n.app) + "\t" + clean(n.aumid) + "\t" + clean(n.title) + "\t" + clean(n.text) + "\n"; return r; }
std::optional<Notices> unpack_notices(const std::string& t) {
  if (!t.starts_with("da\n")) return {}; Notices v; size_t at = 3; while (at < t.size() && v.size() < kMostNotices) { auto e = t.find('\n', at); if (e == t.npos) break; std::vector<std::string> f; size_t a = at; while (f.size() < 6) { auto b = t.find('\t', a); if (b == t.npos || b > e) b = e; f.push_back(t.substr(a, b - a)); a = b + 1; if (b == e) break; } at = e + 1; if (f.size() == 6) v.push_back({uint32_t(strtoul(f[0].c_str(), nullptr, 10)), wide(f[2]), wide(f[3]), wide(f[4]), wide(f[5]), strtoll(f[1].c_str(), nullptr, 10)}); } return v;
}
uint64_t notices_stamp() { wchar_t p[MAX_PATH]; WIN32_FILE_ATTRIBUTE_DATA a{}; if (!ExpandEnvironmentStringsW(L"%LOCALAPPDATA%\\Microsoft\\Windows\\Notifications\\wpndatabase.db-wal", p, MAX_PATH) || !GetFileAttributesExW(p, GetFileExInfoStandard, &a)) return GetTickCount64() / 60'000 + 1; return uint64_t(a.ftLastWriteTime.dwHighDateTime) << 32 | a.ftLastWriteTime.dwLowDateTime; }  // fără fișier: o dată pe minut
std::map<std::wstring, int> count_by_app(const Notices& v) { std::map<std::wstring, int> m; for (auto& n : v) if (!n.aumid.empty()) ++m[n.aumid]; return m; }
std::wstring badge_text(int n) { return n > 9 ? L"9+" : std::to_wstring(n); }
std::wstring notice_time(int64_t ms, int64_t now) { auto a = local_time(ms), b = local_time(now); return a.wDay == b.wDay && a.wMonth == b.wMonth && a.wYear == b.wYear ? clock_hm(ms) : now - ms < 48 * 3'600'000ll && local_time(ms + 86'400'000).wDay == b.wDay ? ro::kYesterday : std::to_wstring(a.wDay) + L" " + ro::kMonths[a.wMonth - 1]; }
