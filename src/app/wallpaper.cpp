// SPDX-License-Identifier: GPL-3.0-only
#include "app/wallpaper.h"
#include "app/backdrop.h"
#include "core/format_ro.h"
#include "core/json.h"
#include "ui/canvas.h"
#include <windows.h>
#include <shobjidl.h>
#include <winrt/base.h>
#include <algorithm>
#include <fstream>
#include <sstream>
namespace fs = std::filesystem;
static fs::path note(const fs::path& d) { return d / L"fundal" / L"inainte.json"; }
bool wall_is_ours(const std::wstring& f) { auto n = fs::path(f).filename().wstring(); return n.starts_with(L"iarna-") || n.starts_with(L"fundal-"); }
static fs::path mark(const fs::path& d) { return d / L"fundal" / L"acum.txt"; }
std::string wall_now(const fs::path& d) { std::ifstream i(mark(d)); std::string s; std::getline(i, s); return s; }
bool wall_saved(const fs::path& d) { std::error_code e; return fs::exists(note(d), e); }
bool put_winter(Walls& w, const fs::path& dir, const fs::path& pic) {
  std::error_code e; if (!fs::exists(pic, e) || !w.still()) return false; auto v = w.screens(); if (v.empty()) return false;
  if (!wall_saved(dir)) {  // fără copie bună nu schimbăm nimic
    fs::create_directories(dir / L"fundal", e); js::JsonObject o; js::JsonArray a; int n = 0;
    for (auto& s : v) { fs::path f = w.get(s); js::JsonObject q; q.Insert(L"screen", js::JsonValue::CreateStringValue(s)); if (!f.empty()) { if (wall_is_ours(f)) continue; auto copy = dir / L"fundal" / (L"vechi-" + std::to_wstring(n++) + f.extension().wstring()); fs::copy_file(f, copy, fs::copy_options::overwrite_existing, e); if (e) return false; q.Insert(L"file", js::JsonValue::CreateStringValue(f.wstring())); q.Insert(L"copy", js::JsonValue::CreateStringValue(copy.wstring())); } a.Append(q); }
    o.Insert(L"fit", js::n(w.fit())); o.Insert(L"screens", a); auto t = note(dir), tmp = fs::path(t) += L".nou"; { std::ofstream f(tmp, std::ios::binary); f << js::text(o); if (!f.good()) return false; } fs::rename(tmp, t, e); if (e) return false;
  }
  bool ok = false; for (auto& s : v) ok |= w.put(s, pic.wstring()); if (ok) w.fit(4); return ok;
}
bool put_back(Walls& w, const fs::path& dir) {
  std::ifstream i(note(dir), std::ios::binary); if (!i) return false; std::stringstream t; t << i.rdbuf(); i.close(); std::error_code e; auto o = js::object(t.str()); if (!o) { fs::remove(note(dir), e); return false; } bool all = true, any = false;
  auto str = [](const js::JsonObject& q, const wchar_t* k) { return js::is(q, k, js::JsonValueType::String) ? std::wstring(q.GetNamedString(k)) : std::wstring(); };
  if (auto a = js::arr(*o, L"screens")) for (auto const& x : *a) { if (x.ValueType() != js::JsonValueType::Object) continue; auto q = x.GetObject(); auto s = str(q, L"screen"); if (!wall_is_ours(w.get(s))) continue; auto f = str(q, L"file"), c = str(q, L"copy"); bool themes = f.find(L"\\Microsoft\\Windows\\Themes\\") != f.npos; bool ok = w.put(s, !f.empty() && !themes && fs::exists(f, e) ? f : c); all &= ok; any |= ok; }
  if (any) if (auto v = js::num(*o, L"fit"); v && *v >= 0 && *v <= 5) w.fit(int(*v)); if (all) fs::remove(note(dir), e); return any;
}
namespace {
struct Real : Walls {
  winrt::com_ptr<IDesktopWallpaper> d; Real() { (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); (void)CoCreateInstance(CLSID_DesktopWallpaper, nullptr, CLSCTX_ALL, IID_PPV_ARGS(d.put())); }
  static std::wstring take(LPWSTR p) { std::wstring s = p ? p : L""; CoTaskMemFree(p); return s; }
  std::vector<std::wstring> screens() override { std::vector<std::wstring> v; UINT n = 0; if (d) d->GetMonitorDevicePathCount(&n); for (UINT i = 0; i < n; ++i) { LPWSTR p = nullptr; RECT r; if (FAILED(d->GetMonitorDevicePathAt(i, &p))) continue; auto s = take(p); if (SUCCEEDED(d->GetMonitorRECT(s.c_str(), &r)) && r.right > r.left) v.push_back(s); } return v; }
  std::wstring get(const std::wstring& s) override { LPWSTR p = nullptr; return d && SUCCEEDED(d->GetWallpaper(s.c_str(), &p)) ? take(p) : L""; } bool put(const std::wstring& s, const std::wstring& f) override { return d && SUCCEEDED(f.empty() ? d->Enable(FALSE) : d->SetWallpaper(s.c_str(), f.c_str())); }
  int fit() override { DESKTOP_WALLPAPER_POSITION p = DWPOS_FILL; if (d) d->GetPosition(&p); return int(p); } void fit(int p) override { if (d) d->SetPosition(DESKTOP_WALLPAPER_POSITION(p)); }
  bool still() override { DESKTOP_SLIDESHOW_STATE s{}; if (!d || (SUCCEEDED(d->GetStatus(&s)) && (s & DSS_SLIDESHOW))) return false; auto num = [](const wchar_t* k, const wchar_t* v) { DWORD x = 0, n = sizeof x; return RegGetValueW(HKEY_CURRENT_USER, k, v, RRF_RT_REG_DWORD, nullptr, &x, &n) == ERROR_SUCCESS ? int(x) : -1; }; return num(L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\Wallpapers", L"BackgroundType") != 3 && num(L"Software\\Microsoft\\Windows\\CurrentVersion\\DesktopSpotlight\\Settings", L"EnabledState") != 1; }
};
}  // namespace
std::unique_ptr<Walls> windows_walls() { return std::make_unique<Real>(); }
bool can_change_wall() { return Real().still(); }
int wallpaper_helper(const std::wstring& what, const fs::path& dir) {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2); auto w = windows_walls(); std::error_code e; if (what == L"scoate") { bool ok = put_back(*w, dir); fs::remove(mark(dir), e); return ok ? 0 : 1; } std::string id = narrow(what); if (!find_backdrop(key_backdrop(id))) return 4; if (!w->still()) return 2;
  int W = std::clamp(GetSystemMetrics(SM_CXSCREEN), 640, 7680), H = std::clamp(GetSystemMetrics(SM_CYSCREEN), 400, 4320); auto f = dir / L"fundal" / (L"fundal-" + what + L"-" + std::to_wstring(W) + L"x" + std::to_wstring(H) + L".jpg"); fs::create_directories(f.parent_path(), e);
  if (!fs::exists(f, e)) { auto px = draw_wall(id, W, H); auto tmp = fs::path(f) += L".nou"; if (!save_jpg(tmp, px, W, H)) return 3; fs::rename(tmp, f, e); if (e) return 3; }
  if (!put_winter(*w, dir, f)) return 1; std::ofstream(mark(dir)) << id; for (auto& q : fs::directory_iterator(dir / L"fundal", e)) if (auto n = q.path().filename().wstring(); n.starts_with(L"fundal-") && q.path() != f) { std::error_code no; fs::remove(q.path(), no); } return 0;  // desenele noastre vechi; pozele omului se numesc „vechi-…” și rămân
}
