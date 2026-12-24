// SPDX-License-Identifier: GPL-3.0-only
#include "app/wallpaper.h"
#include "app/backdrop.h"
#include "app/my_pictures.h"
#include "core/format_ro.h"
#include "core/json.h"
#include "ui/canvas.h"
#include <windows.h>
#include <shobjidl.h>
#include <winrt/base.h>
#include <algorithm>
#include <fstream>
#include <optional>
#include <sstream>
namespace fs = std::filesystem;
static fs::path note(const fs::path& d) { return d / L"fundal" / L"inainte.json"; }
bool wall_is_ours(const std::wstring& f) { auto n = fs::path(f).filename().wstring(); return n.starts_with(L"iarna-") || n.starts_with(L"fundal-"); }
static fs::path mark(const fs::path& d) { return d / L"fundal" / L"acum.txt"; }
std::string wall_now(const fs::path& d) { std::ifstream i(mark(d)); std::string s; std::getline(i, s); return s; }
bool wall_saved(const fs::path& d) { std::error_code e; return fs::exists(note(d), e); }
std::string wall_shape(const fs::path& d) { std::ifstream i(mark(d)); std::string s; std::getline(i, s); s.clear(); std::getline(i, s); return s; }
namespace {
struct Old { std::wstring screen, file, copy; }; struct Note { int fit = 4; std::vector<Old> v; };  // ce avea omul pe fiecare monitor
std::optional<Note> read_note(const fs::path& dir) {
  std::ifstream i(note(dir), std::ios::binary); if (!i) return {}; std::stringstream t; t << i.rdbuf(); Note n; auto o = js::object(t.str()); if (!o) return n; if (auto f = js::num(*o, L"fit"); f && *f >= 0 && *f <= 5) n.fit = int(*f);
  auto str = [](const js::JsonObject& q, const wchar_t* k) { return js::is(q, k, js::JsonValueType::String) ? std::wstring(q.GetNamedString(k)) : std::wstring(); }; if (auto a = js::arr(*o, L"screens")) for (auto const& x : *a) if (x.ValueType() == js::JsonValueType::Object) { auto q = x.GetObject(); n.v.push_back({str(q, L"screen"), str(q, L"file"), str(q, L"copy")}); } return n;
}
bool write_note(const fs::path& dir, const Note& n) {
  std::error_code e; if (n.v.empty()) { fs::remove(note(dir), e); return true; } js::JsonObject o; js::JsonArray a; auto text = [](const std::wstring& s) { return js::JsonValue::CreateStringValue(s); };
  for (auto& x : n.v) { js::JsonObject q; q.Insert(L"screen", text(x.screen)); if (!x.file.empty()) { q.Insert(L"file", text(x.file)); q.Insert(L"copy", text(x.copy)); } a.Append(q); }
  o.Insert(L"fit", js::n(n.fit)); o.Insert(L"screens", a); auto t = note(dir), tmp = fs::path(t) += L".nou"; { std::ofstream f(tmp, std::ios::binary); f << js::text(o); if (!f.good()) return false; } fs::rename(tmp, t, e); return !e;
}
}  // namespace
bool put_winter(Walls& w, const fs::path& dir, const WallPicture& picture) {
  std::error_code e; if (!w.still()) return false; auto v = w.screens(); std::vector<fs::path> pics; bool have = false; for (auto& s : v) { pics.push_back(picture(w.size(s))); have |= fs::exists(pics.back(), e); } if (!have) return false;
  auto old = read_note(dir); Note n = old ? *old : Note{w.fit(), {}}; bool news = !old; fs::create_directories(dir / L"fundal", e);
  for (auto& s : v) {  // și monitorul legat mai târziu, și poza schimbată de om între timp; fără copie bună nu schimbăm nimic
    fs::path f = w.get(s); if (!f.empty() && wall_is_ours(f)) continue; auto i = std::find_if(n.v.begin(), n.v.end(), [&](auto& x) { return x.screen == s; }); if (f.empty()) { if (i == n.v.end()) n.v.push_back({s, L"", L""}); else i->file = i->copy = L""; news = true; continue; }
    if (i != n.v.end() && i->file == f.wstring() && fs::exists(i->copy, e)) continue; fs::path copy; for (int k = 0;; ++k) { copy = dir / L"fundal" / (L"vechi-" + std::to_wstring(k) + f.extension().wstring()); if (std::none_of(n.v.begin(), n.v.end(), [&](auto& x) { return x.screen != s && fs::path(x.copy).stem() == copy.stem(); })) break; }
    if (!fs::equivalent(f, copy, e)) { e.clear(); fs::copy_file(f, copy, fs::copy_options::overwrite_existing, e); if (e) return false; } if (i == n.v.end()) n.v.push_back({s, f.wstring(), copy.wstring()}); else *i = {s, f.wstring(), copy.wstring()}; news = true;
  }
  if (news && !write_note(dir, n)) return false; bool ok = false; for (size_t i = 0; i < v.size(); ++i) if (fs::exists(pics[i], e)) ok |= w.put(v[i], pics[i].wstring()); if (ok) w.fit(4); return ok;
}
bool put_back(Walls& w, const fs::path& dir) {
  auto n = read_note(dir); if (!n) return false; std::error_code e; auto all = w.screens(); std::vector<Old> later; bool any = false; auto give = [&](const std::wstring& s, const Old& x) { bool themes = x.file.find(L"\\Microsoft\\Windows\\Themes\\") != x.file.npos; bool ok = w.put(s, !x.file.empty() && !themes && fs::exists(x.file, e) ? x.file : x.copy); any |= ok; return ok; };
  for (auto& x : n->v) if (std::find(all.begin(), all.end(), x.screen) == all.end()) later.push_back(x); else if (wall_is_ours(w.get(x.screen)) && !give(x.screen, x)) later.push_back(x);  // monitorul scos acum își primește poza când e legat din nou
  if (!n->v.empty()) for (auto& s : all) if (std::none_of(n->v.begin(), n->v.end(), [&](auto& x) { return x.screen == s; }) && wall_is_ours(w.get(s))) give(s, n->v.front());
  if (any) w.fit(n->fit); n->v = std::move(later); write_note(dir, *n); return any;
}
namespace {
struct Seen { std::wstring path; SIZE px; };
std::vector<Seen> real_screens() {  // mărimea în pixeli adevărați, nu cea micșorată de scara din Windows
  std::vector<Seen> v; EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR m, HDC, LPRECT, LPARAM p) -> BOOL { MONITORINFOEXW i{}; i.cbSize = sizeof i; if (!GetMonitorInfoW(m, &i)) return TRUE; DISPLAY_DEVICEW d{sizeof d}; if (!EnumDisplayDevicesW(i.szDevice, 0, &d, EDD_GET_DEVICE_INTERFACE_NAME)) d.DeviceID[0] = 0; reinterpret_cast<std::vector<Seen>*>(p)->push_back({d.DeviceID, {i.rcMonitor.right - i.rcMonitor.left, i.rcMonitor.bottom - i.rcMonitor.top}}); return TRUE; }, LPARAM(&v)); return v; }
struct Real : Walls {
  winrt::com_ptr<IDesktopWallpaper> d; Real() { (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); (void)CoCreateInstance(CLSID_DesktopWallpaper, nullptr, CLSCTX_ALL, IID_PPV_ARGS(d.put())); }
  static std::wstring take(LPWSTR p) { std::wstring s = p ? p : L""; CoTaskMemFree(p); return s; }
  std::vector<std::wstring> screens() override { std::vector<std::wstring> v; UINT n = 0; if (d) d->GetMonitorDevicePathCount(&n); for (UINT i = 0; i < n; ++i) { LPWSTR p = nullptr; RECT r; if (FAILED(d->GetMonitorDevicePathAt(i, &p))) continue; auto s = take(p); if (SUCCEEDED(d->GetMonitorRECT(s.c_str(), &r)) && r.right > r.left) v.push_back(s); } return v; }
  std::wstring get(const std::wstring& s) override { LPWSTR p = nullptr; return d && SUCCEEDED(d->GetWallpaper(s.c_str(), &p)) ? take(p) : L""; } bool put(const std::wstring& s, const std::wstring& f) override { return d && SUCCEEDED(f.empty() ? d->Enable(FALSE) : d->SetWallpaper(s.c_str(), f.c_str())); }
  SIZE size(const std::wstring& s) override { for (auto& x : real_screens()) if (!_wcsicmp(x.path.c_str(), s.c_str())) return x.px; RECT r{}; if (d) d->GetMonitorRECT(s.c_str(), &r); return {r.right - r.left, r.bottom - r.top}; }
  int fit() override { DESKTOP_WALLPAPER_POSITION p = DWPOS_FILL; if (d) d->GetPosition(&p); return int(p); } void fit(int p) override { if (d) d->SetPosition(DESKTOP_WALLPAPER_POSITION(p)); }
  bool still() override { DESKTOP_SLIDESHOW_STATE s{}; if (!d || (SUCCEEDED(d->GetStatus(&s)) && (s & DSS_SLIDESHOW))) return false; auto num = [](const wchar_t* k, const wchar_t* v) { DWORD x = 0, n = sizeof x; return RegGetValueW(HKEY_CURRENT_USER, k, v, RRF_RT_REG_DWORD, nullptr, &x, &n) == ERROR_SUCCESS ? int(x) : -1; }; return num(L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Wallpapers", L"BackgroundType") != 3 && num(L"Software\\Microsoft\\Windows\\CurrentVersion\\DesktopSpotlight\\Settings", L"EnabledState") != 1; }
};
}  // namespace
std::string screens_shape() {
  std::vector<std::string> v; for (auto& x : real_screens()) { uint32_t n = 2166136261u; for (wchar_t c : x.path) { n ^= uint32_t(towlower(c)); n *= 16777619u; } v.push_back(std::to_string(x.px.cx) + "x" + std::to_string(x.px.cy) + "-" + std::to_string(n % 100000)); } std::sort(v.begin(), v.end()); std::string r; for (auto& s : v) r += (r.empty() ? "" : " ") + s; return r; }
std::unique_ptr<Walls> windows_walls() { return std::make_unique<Real>(); }
bool can_change_wall() { return Real().still(); }
int wallpaper_helper(const std::wstring& what, const fs::path& dir) {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); auto w = windows_walls(); std::error_code e; if (what == L"scoate") { bool ok = put_back(*w, dir); fs::remove(mark(dir), e); return ok ? 0 : 1; } std::string id = narrow(what); use_pictures(dir); if (!find_backdrop(key_backdrop(id)) && !is_my_picture(key_backdrop(id))) return 4; if (!w->still()) return 2;
  auto shape = screens_shape(); std::vector<fs::path> made; fs::create_directories(dir / L"fundal", e);
  auto picture = [&](SIZE z) -> fs::path {  // desenată exact pe mărimea monitorului: umple ecranul fără să fie întinsă sau tăiată
    if (z.cx < 1 || z.cy < 1) z = {GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)}; int W = std::clamp(int(z.cx), 640, 7680), H = std::clamp(int(z.cy), 400, 7680); auto f = dir / L"fundal" / (L"fundal-" + what + L"-" + std::to_wstring(W) + L"x" + std::to_wstring(H) + L".jpg"); std::error_code q; if (!fs::exists(f, q)) { auto px = draw_wall(id, W, H); if (px.empty()) return {}; auto tmp = fs::path(f) += L".nou"; if (!save_jpg(tmp, px, W, H)) return {}; fs::rename(tmp, f, q); if (q) return {}; } made.push_back(f); return f; };
  if (!put_winter(*w, dir, picture)) return made.empty() ? 3 : 1; std::ofstream(mark(dir)) << id << "\n" << shape; for (auto& q : fs::directory_iterator(dir / L"fundal", e)) if (auto n = q.path().filename().wstring(); n.starts_with(L"fundal-") && std::find(made.begin(), made.end(), q.path()) == made.end()) { std::error_code no; fs::remove(q.path(), no); } return 0;  // desenele noastre vechi; pozele omului se numesc „vechi-…” și rămân
}
