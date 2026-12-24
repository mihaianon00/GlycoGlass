// SPDX-License-Identifier: GPL-3.0-only
#include "app/apps.h"
#include <objbase.h>
#include <appmodel.h>
#include <propidl.h>
#include <dwmapi.h>
#include <propkey.h>
#include <propsys.h>
#include <propvarutil.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <winrt/base.h>
#include <algorithm>
#include <filesystem>
#include <map>
#pragma comment(lib, "dwmapi")
#pragma comment(lib, "propsys")
#pragma comment(lib, "version")
using winrt::com_ptr; namespace fs = std::filesystem;
static void com() { thread_local bool once = (CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED), true); (void)once; }
static bool same(const std::wstring& a, const std::wstring& b) { return !a.empty() && CompareStringOrdinal(a.c_str(), int(a.size()), b.c_str(), int(b.size()), TRUE) == CSTR_EQUAL; }
static bool ends(const std::wstring& s, std::wstring_view e) { return s.size() >= e.size() && CompareStringOrdinal(s.c_str() + s.size() - e.size(), int(e.size()), e.data(), int(e.size()), TRUE) == CSTR_EQUAL; }
bool is_app_window(const WindowFacts& w) {
  if (!w.visible || w.cloaked || !w.titled) return false; for (auto c : {L"Progman", L"WorkerW", L"Shell_TrayWnd", L"Shell_SecondaryTrayWnd", L"Windows.UI.Core.CoreWindow"}) if (w.cls == c) return false;
  return w.app_style || (!w.owned && !w.tool && !w.no_activate);
}
bool same_app(const AppId& p, const AppId& w) {
  if (same(p.aumid, w.aumid)) return true; if (p.aumid.find(L"_crx_") != p.aumid.npos || w.aumid.find(L"_crx_") != w.aumid.npos) return false;  // pagini instalate din Chrome sau Edge
  return same(p.exe, w.exe) && !ends(p.exe, L"\\ApplicationFrameHost.exe");
}
std::vector<BarApp> merge_apps(const std::vector<KnownPin>& pins, const std::vector<AppWindow>& ws, HWND front, bool running, const std::vector<BarApp>& before) {
  std::vector<BarApp> r, extra; for (auto& p : pins) r.push_back({p.pin.name, p.pin.target, p.id, true}); for (auto& b : before) if (!b.pinned) extra.push_back({b.name, b.target, b.id});
  for (auto& w : ws) {
    BarApp* to = nullptr; for (auto& a : r) if (same(a.id.aumid, w.id.aumid)) { to = &a; break; } if (!to) for (auto& a : r) if (same_app(a.id, w.id)) { to = &a; break; }
    if (!to && !running) continue; if (!to) for (auto& a : extra) if (same_app(a.id, w.id)) { to = &a; break; } if (!to) { extra.push_back({L"", L"", w.id}); to = &extra.back(); }
    to->windows.push_back(w.h); if (w.h == front) to->active = true;
  }
  for (auto& a : extra) if (!a.windows.empty()) r.push_back(std::move(a)); return r;
}
static std::wstring aumid_of(IPropertyStore* s) { PROPVARIANT v; PropVariantInit(&v); std::wstring r; if (SUCCEEDED(s->GetValue(PKEY_AppUserModel_ID, &v)) && v.vt == VT_LPWSTR && v.pwszVal) r = v.pwszVal; PropVariantClear(&v); return r; }
bool describe_window(HWND h, AppWindow& o) {
  WindowFacts f; wchar_t c[128] = L"", t[256] = L""; GetClassNameW(h, c, 128); f.cls = c; f.visible = IsWindowVisible(h); auto ex = GetWindowLongPtrW(h, GWL_EXSTYLE); f.tool = ex & WS_EX_TOOLWINDOW; f.app_style = ex & WS_EX_APPWINDOW; f.no_activate = ex & WS_EX_NOACTIVATE; HWND ow = GetWindow(h, GW_OWNER); f.owned = ow && IsWindowVisible(ow);
  if (!f.visible) return false; InternalGetWindowText(h, t, 256); f.titled = t[0] != 0; DWORD k = 0; DwmGetWindowAttribute(h, DWMWA_CLOAKED, &k, sizeof k); f.cloaked = k != 0; if (!is_app_window(f)) return false;
  o.h = h; o.title = t; o.minimized = IsIconic(h); DWORD pid = 0; GetWindowThreadProcessId(h, &pid); if (pid == GetCurrentProcessId()) return false; struct Known { DWORD pid; ULONGLONG first; AppId id; }; static std::map<HWND, Known> known; auto now = GetTickCount64(); if (known.size() > 400) known.clear(); if (auto i = known.find(h); i != known.end()) { if (i->second.pid != pid) known.erase(i); else if (now - i->second.first > 4000 && !(i->second.id == AppId{})) { o.id = i->second.id; return true; } }
  if (HANDLE p = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid)) { wchar_t e[1024]; DWORD n = 1024; if (QueryFullProcessImageNameW(p, 0, e, &n)) o.id.exe = e; wchar_t q[APPLICATION_USER_MODEL_ID_MAX_LENGTH]; UINT32 z = APPLICATION_USER_MODEL_ID_MAX_LENGTH; if (GetApplicationUserModelId(p, &z, q) == ERROR_SUCCESS) o.id.aumid = q; CloseHandle(p); }
  com_ptr<IPropertyStore> s; if (SUCCEEDED(SHGetPropertyStoreForWindow(h, IID_PPV_ARGS(s.put())))) if (auto a = aumid_of(s.get()); !a.empty()) o.id.aumid = a; auto [i, fresh] = known.try_emplace(h, Known{pid, now, {}}); if (!fresh && now - i->second.first > 4000) i->second.id = o.id; return !o.id.exe.empty() || !o.id.aumid.empty();
}
std::vector<AppWindow> list_windows() { std::vector<AppWindow> v; EnumWindows([](HWND h, LPARAM p) -> BOOL { AppWindow w; if (describe_window(h, w)) reinterpret_cast<std::vector<AppWindow>*>(p)->push_back(std::move(w)); return TRUE; }, LPARAM(&v)); return v; }
RectI frame_of(HWND h) { RECT r{}; if (FAILED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof r))) GetWindowRect(h, &r); return {r.left, r.top, r.right - r.left, r.bottom - r.top}; }
AppId identify(const std::wstring& t) {
  com();  AppId i; constexpr std::wstring_view kStore = L"shell:AppsFolder\\"; if (t.size() > kStore.size() && same(t.substr(0, kStore.size()), std::wstring(kStore))) { i.aumid = t.substr(kStore.size()); return i; } if (!ends(t, L".lnk")) { i.exe = t; return i; }
  com_ptr<IShellLinkW> l; if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(l.put()))) || FAILED(l.as<IPersistFile>()->Load(t.c_str(), STGM_READ))) return i;
  wchar_t p[MAX_PATH] = L""; if (l->GetPath(p, MAX_PATH, nullptr, 0) == S_OK) i.exe = p; if (auto s = l.try_as<IPropertyStore>()) i.aumid = aumid_of(s.get()); if (i.exe.empty() && i.aumid.empty()) i.exe = t; return i;
}
static std::wstring shell_name(const std::wstring& path) { com(); com_ptr<IShellItem> s; LPWSTR n = nullptr; if (FAILED(SHCreateItemFromParsingName(path.c_str(), nullptr, IID_PPV_ARGS(s.put()))) || FAILED(s->GetDisplayName(SIGDN_NORMALDISPLAY, &n))) return {}; std::wstring r = n; CoTaskMemFree(n); return r; }
static std::wstring store_path(const std::wstring& id) { return L"shell:AppsFolder\\" + id; }
std::wstring app_name(const AppId& i, const std::wstring& title) {
  if (!i.aumid.empty()) if (auto n = shell_name(store_path(i.aumid)); !n.empty()) return n; if (i.exe.empty()) return title; DWORD z = 0, n = GetFileVersionInfoSizeW(i.exe.c_str(), &z);
  if (n) { std::vector<BYTE> b(n); struct { WORD l, c; }* tr = nullptr; UINT k = 0; if (GetFileVersionInfoW(i.exe.c_str(), 0, n, b.data()) && VerQueryValueW(b.data(), L"\\VarFileInfo\\Translation", reinterpret_cast<void**>(&tr), &k) && k >= 4) { wchar_t q[80], *v = nullptr; swprintf_s(q, L"\\StringFileInfo\\%04x%04x\\FileDescription", tr->l, tr->c); if (VerQueryValueW(b.data(), q, reinterpret_cast<void**>(&v), &k) && k > 1) return v; } }
  return fs::path(i.exe).stem().wstring();
}
std::wstring pin_target(const AppId& i) { com(); if (!i.aumid.empty()) { com_ptr<IShellItem> s; if (SUCCEEDED(SHCreateItemFromParsingName(store_path(i.aumid).c_str(), nullptr, IID_PPV_ARGS(s.put())))) return store_path(i.aumid); } return i.exe; }
std::vector<std::vector<uint8_t>> pin_list(std::span<const uint8_t> b) {
  std::vector<std::vector<uint8_t>> v; size_t i = 0; while (i + 5 <= b.size() && b[i] == 0) {
    uint32_t n; memcpy(&n, b.data() + i + 1, 4); i += 5; if (n < 4 || n > b.size() - i || n > 65'536) break; std::vector<uint8_t> d(b.begin() + ptrdiff_t(i), b.begin() + ptrdiff_t(i + n)); i += n;
    size_t k = 0; bool good = false; while (k + 2 <= d.size()) { uint16_t z; memcpy(&z, d.data() + k, 2); if (z == 0) { good = k > 0; break; } if (z < 2 || k + z > d.size()) break; k += z; if (k == d.size()) { good = true; break; } } if (!good) continue; d.push_back(0); d.push_back(0); v.push_back(std::move(d)); }  // fiecare bucată se verifică înainte să ajungă la Windows
  return v;
}
std::wstring pin_place(const std::wstring& s) { if (s.size() > 2 && ((iswalpha(s[0]) && s[1] == L':') || s.starts_with(L"\\\\"))) return s; auto i = s.rfind(L'\\'); auto id = i == s.npos ? s : s.substr(i + 1); return id.empty() || id.starts_with(L"::") ? L"" : L"shell:AppsFolder\\" + id; }
static std::vector<Pin> folder_pins() {
  std::vector<Pin> v; PWSTR a = nullptr; if (FAILED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &a))) return v; fs::path d = fs::path(a) / L"Microsoft\\Internet Explorer\\Quick Launch\\User Pinned\\TaskBar"; CoTaskMemFree(a); std::error_code e; std::vector<std::pair<fs::file_time_type, Pin>> t;
  for (auto& f : fs::directory_iterator(d, e)) if (ends(f.path().wstring(), L".lnk")) t.push_back({f.last_write_time(e), {f.path().stem().wstring(), f.path().wstring()}});
  std::sort(t.begin(), t.end(), [](auto& x, auto& y) { bool ex = ends(x.second.target, L"\\File Explorer.lnk"), ey = ends(y.second.target, L"\\File Explorer.lnk"); return ex != ey ? ex : x.first < y.first; }); for (auto& x : t) v.push_back(std::move(x.second)); return v;
}
std::vector<Pin> windows_pins(const fs::path& keep) {
  com(); DWORD n = 0; constexpr auto kKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Taskband"; std::vector<uint8_t> b; if (RegGetValueW(HKEY_CURRENT_USER, kKey, L"Favorites", RRF_RT_REG_BINARY, nullptr, nullptr, &n) == ERROR_SUCCESS && n < 4'000'000) { b.resize(n); if (RegGetValueW(HKEY_CURRENT_USER, kKey, L"Favorites", RRF_RT_REG_BINARY, nullptr, b.data(), &n) != ERROR_SUCCESS) b.clear(); else b.resize(n); }
  auto name = [](const std::vector<uint8_t>& d, SIGDN k) { PWSTR s = nullptr; std::wstring r; if (SUCCEEDED(SHGetNameFromIDList(reinterpret_cast<PCIDLIST_ABSOLUTE>(d.data()), k, &s)) && s) { r = s; CoTaskMemFree(s); } return r; };
  std::vector<Pin> v; for (auto& d : pin_list(b)) { auto path = name(d, SIGDN_DESKTOPABSOLUTEPARSING); if (path.empty()) continue; std::error_code e; Pin p; p.name = name(d, SIGDN_NORMALDISPLAY); if (ends(p.name, L".lnk")) p.name.resize(p.name.size() - 4); p.target = pin_place(path); if (p.target.empty() || (!p.target.starts_with(L"shell:") && !fs::exists(p.target, e))) continue; if (v.size() < 60) v.push_back(std::move(p)); }
  if (v.empty()) v = folder_pins();
  if (!keep.empty()) for (auto& p : v) if (ends(p.target, L".lnk")) { std::error_code e; fs::create_directories(keep, e); auto to = keep / fs::path(p.target).filename(); if (fs::copy_file(p.target, to, fs::copy_options::overwrite_existing, e)) p.target = to.wstring(); }
  return v;
}
bool launch_app(const std::wstring& t, const std::wstring& file) {
  com();  std::wstring arg = file.empty() ? L"" : L"\"" + file + L"\""; SHELLEXECUTEINFOW s{sizeof s}; s.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC; s.lpFile = t.c_str(); s.lpParameters = arg.empty() ? nullptr : arg.c_str(); s.nShow = SW_SHOWNORMAL; return ShellExecuteExW(&s) != FALSE;
}
void show_window(HWND h) { if (IsIconic(h)) ShowWindowAsync(h, SW_RESTORE); SetForegroundWindow(h); }
Picture picture_of(HBITMAP b) {
  Picture p; BITMAP m{}; if (!b || !GetObjectW(b, sizeof m, &m) || m.bmWidth < 1 || m.bmHeight == 0) return p; int w = m.bmWidth, h = std::abs(m.bmHeight); std::vector<uint32_t> px(size_t(w) * h); BITMAPINFO i{}; i.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}; HDC dc = GetDC(nullptr); bool ok = GetDIBits(dc, b, 0, h, px.data(), &i, DIB_RGB_COLORS) == h; ReleaseDC(nullptr, dc); if (!ok) return p;
  bool any = std::any_of(px.begin(), px.end(), [](uint32_t x) { return x >> 24; }); for (auto& x : px) { uint32_t a = any ? x >> 24 : 255; auto k = [&](int s) { return std::min(x >> s & 255, a) << s; }; x = a << 24 | k(16) | k(8) | k(0); } p.w = w; p.h = h; p.px = std::move(px); return p;
}
Picture without_frame(Picture p) {
  constexpr int in = 48; int n = p.w, a = (n - in) / 2, band = std::max(2, n / 25), frame = 0, body = 0; if (n != p.h || a < 4) return p;
  for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) { if (p.px[size_t(y) * n + x] >> 24 < 9) continue; if (x >= a && y >= a && x < a + in && y < a + in) ++body; else if (std::min({x, y, n - 1 - x, n - 1 - y}) < band) ++frame; else return p; }
  if (!frame || !body) return p; Picture q{in, in, {}}; for (int y = 0; y < in; ++y) q.px.insert(q.px.end(), p.px.begin() + (size_t(y) + a) * n + a, p.px.begin() + (size_t(y) + a) * n + a + in); return q;
}
struct Plate { bool on = false; RectI ink; uint32_t ground = 0; };
static Plate plate_of(const Picture& p) {
  Plate r; int n = p.w; if (n != p.h || n < 24) return r; auto off = [&](uint32_t q) { int d = 0; for (int k : {0, 8, 16}) d = std::max(d, std::abs(int(q >> k & 255) - int(p.px[0] >> k & 255))); return d; };
  for (int i : {0, n - 1, n * (n - 1), n * n - 1}) if (p.px[size_t(i)] >> 24 < 250 || off(p.px[size_t(i)]) > 12) return r;
  int x0 = n, y0 = n, x1 = -1, y1 = -1; for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) { auto q = p.px[size_t(y) * n + x]; if (q >> 24 < 250) return r; if (off(q) <= 36) continue; x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
  if (x1 - x0 < 3 || y1 - y0 < 3) return r; r.on = true; r.ink = {x0, y0, x1 - x0 + 1, y1 - y0 + 1}; r.ground = p.px[0]; return r;
}
Picture plate_fit(Picture p, const std::function<Picture(int)>& bigger) {
  auto a = plate_of(p); if (!a.on) return p; int side = std::max(a.ink.w, a.ink.h); bool less = side < p.w * .45f, more = side > p.w * .86f; if (!less && !more) return p;
  if (less) if (auto q = bigger(256); q.w > p.w) if (auto b = plate_of(q); b.on && std::max(b.ink.w, b.ink.h) < q.w * .45f) { p = std::move(q); a = b; side = std::max(a.ink.w, a.ink.h); }  // mărim din poza mare, ca semnul să rămână clar
  int n = std::max(8, int(side / (less ? .56f : .66f) + .5f)), fx = a.ink.x + a.ink.w / 2 - n / 2, fy = a.ink.y + a.ink.h / 2 - n / 2; Picture o{n, n, std::vector<uint32_t>(size_t(n) * n, a.ground)};
  for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) if (int sx = x + fx, sy = y + fy; sx >= 0 && sy >= 0 && sx < p.w && sy < p.h) o.px[size_t(y) * n + x] = p.px[size_t(sy) * p.w + sx]; return o;
}
static Picture from_icon(HICON i) { ICONINFO f{}; if (!i || !GetIconInfo(i, &f)) return {}; auto p = picture_of(f.hbmColor); if (f.hbmColor) DeleteObject(f.hbmColor); if (f.hbmMask) DeleteObject(f.hbmMask); return p; }
Picture app_icon(const std::wstring& t, HWND h, int px) {
  com();  if (!t.empty()) { com_ptr<IShellItemImageFactory> f; auto at = [&](int n) { HBITMAP b = nullptr; Picture p; if (SUCCEEDED(f->GetImage({n, n}, SIIGBF_ICONONLY | SIIGBF_BIGGERSIZEOK, &b))) { p = picture_of(b); DeleteObject(b); } return p; };
    if (SUCCEEDED(SHCreateItemFromParsingName(t.c_str(), nullptr, IID_PPV_ARGS(f.put())))) if (auto p = plate_fit(without_frame(at(px)), at); !p.empty()) return p; }
  if (h) { DWORD_PTR r = 0; if (!SendMessageTimeoutW(h, WM_GETICON, ICON_BIG, 0, SMTO_ABORTIFHUNG, 100, &r) || !r) r = GetClassLongPtrW(h, GCLP_HICON); return from_icon(HICON(r)); } return {};
}
