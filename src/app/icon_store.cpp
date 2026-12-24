// SPDX-License-Identifier: GPL-3.0-only
#include "app/icon_store.h"
#include "core/safely.h"
#include "app/file_ops.h"
#include "core/desk_model.h"
#include "ui/canvas.h"
#include <algorithm>
#include <atomic>
#include <cstring>
#include <format>
#include <fstream>
#include <thread>
namespace fs = std::filesystem; using Clock = fs::file_time_type::clock;
struct Head { char tag[4]; int32_t w, h; }; static constexpr char kTag[4] = {'D', 'L', 'I', '2'};  // 2: iconițele de pe un pătrat de o culoare sunt aduse la mărimea celorlalte
fs::path IconStore::file(const std::wstring& key, int px) const { uint64_t n = 14695981039346656037ull; for (wchar_t c : key) { n ^= uint64_t(c); n *= 1099511628211ull; } return dir_ / std::format(L"{:016x}-{}.icn", n, px); }  // numele programului nu ajunge în numele fișierului
Picture IconStore::get(const std::wstring& key, const std::wstring& source, int px) const {
  auto f = file(key, px); std::error_code e; auto t = fs::last_write_time(f, e); if (e || Clock::now() - t > std::chrono::hours(24 * 7)) return {};
  if (!source.empty()) if (auto s = fs::last_write_time(source, e); !e && s > t) return {};
  auto n = fs::file_size(f, e); Head h; std::ifstream i(f, std::ios::binary); if (e || n < sizeof h || !i.read(reinterpret_cast<char*>(&h), sizeof h) || memcmp(h.tag, kTag, 4) || h.w < 1 || h.h < 1 || h.w > 512 || h.h > 512 || n != sizeof h + size_t(h.w) * h.h * 4) return {};
  Picture p{h.w, h.h, std::vector<uint32_t>(size_t(h.w) * h.h)}; return i.read(reinterpret_cast<char*>(p.px.data()), std::streamsize(p.px.size() * 4)) ? p : Picture{};
}
void IconStore::put(const std::wstring& key, int px, const Picture& p) const {
  if (p.empty() || p.w > 512 || p.h > 512) return; std::error_code e; fs::create_directories(dir_, e); auto f = file(key, px), t = f; t += L".tmp"; Head h; memcpy(h.tag, kTag, 4); h.w = p.w; h.h = p.h;
  { std::ofstream o(t, std::ios::binary | std::ios::trunc); o.write(reinterpret_cast<const char*>(&h), sizeof h); o.write(reinterpret_cast<const char*>(p.px.data()), std::streamsize(p.px.size() * 4)); if (!o) return; } fs::rename(t, f, e);
}
void IconStore::tidy() const { std::error_code e; std::vector<fs::path> old; for (auto& x : fs::directory_iterator(dir_, e)) if (x.path().extension() == L".icn" && Clock::now() - x.last_write_time(e) > std::chrono::hours(24 * 30)) old.push_back(x.path()); for (auto& x : old) fs::remove(x, e); }
int icon_step(int px) { for (int s : {48, 64, 96, 144, 192}) if (px <= s) return s; return 256; }
void give_back_memory() { rest_canvas(); struct { ULONG v, f; } o{1, 0}; HeapSetInformation(nullptr, HEAP_INFORMATION_CLASS(3), &o, sizeof o); HeapCompact(GetProcessHeap(), 0); }  // 3 = HeapOptimizeResources
bool write_wants(const fs::path& f, int px, const std::vector<IconWant>& v) {
  std::error_code e; fs::create_directories(f.parent_path(), e); std::wstring t = std::to_wstring(px) + L"\n"; for (auto& w : v) if ((w.key + w.target).find_first_of(L"\t\n") == std::wstring::npos) t += w.key + L"\t" + w.target + L"\n";
  std::ofstream o(f, std::ios::binary | std::ios::trunc); o.write(reinterpret_cast<const char*>(t.data()), std::streamsize(t.size() * 2)); return bool(o);
}
std::vector<IconWant> read_wants(const fs::path& f, int& px) {
  px = 0; std::error_code e; auto n = fs::file_size(f, e); if (e || n < 4 || n > 1'000'000 || n % 2) return {}; std::wstring t(n / 2, 0); std::ifstream i(f, std::ios::binary); if (!i.read(reinterpret_cast<char*>(t.data()), std::streamsize(n))) return {};
  std::vector<IconWant> v; size_t at = t.find(L'\n'); if (at == t.npos) return {}; px = _wtoi(t.substr(0, at).c_str()); if (px < 16 || px > 256) { px = 0; return {}; }
  while (++at < t.size()) { auto end = t.find(L'\n', at); if (end == t.npos) break; auto l = t.substr(at, end - at); at = end; if (auto k = l.find(L'\t'); k != l.npos && k && k + 1 < l.size()) v.push_back({l.substr(0, k), l.substr(k + 1)}); } return v;
}
void icon_helper(const fs::path& f) {
  int px; auto v = read_wants(f, px); std::error_code e; fs::remove(f, e); if (v.empty()) return; IconStore s(f.parent_path()); std::atomic<size_t> next = 0; std::vector<std::thread> t;  // trei deodată: o iconiță lentă nu le ține pe loc pe celelalte
  for (int k = 0; k < 3; ++k) t.emplace_back([&] { (void)CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED); for (size_t i; (i = next++) < v.size();) { safely([&] { auto& t0 = v[i].target; auto p = v[i].key.starts_with(L"birou|") && desk_group(t0, false) == DeskGroup::Picture ? thumbnail(t0, px, true) : Picture{}; s.put(v[i].key, px, p.empty() ? app_icon(t0, nullptr, px) : p); }); } CoUninitialize(); }); for (auto& x : t) x.join();
}
HANDLE ask_icons(const IconStore& s, int px, const std::vector<IconWant>& v) {
  static int n = 0; auto f = s.dir() / std::format(L"cerere-{}-{}.txt", GetCurrentProcessId(), ++n); wchar_t me[MAX_PATH]; GetModuleFileNameW(nullptr, me, MAX_PATH); auto exe = fs::path(me).parent_path() / L"app.exe"; std::error_code e; if (!fs::exists(exe, e) || !write_wants(f, px, v)) return nullptr;
  std::wstring c = L"\"" + exe.wstring() + L"\" --iconite \"" + f.wstring() + L"\""; STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{}; if (!CreateProcessW(exe.c_str(), c.data(), nullptr, nullptr, FALSE, BELOW_NORMAL_PRIORITY_CLASS, nullptr, nullptr, &si, &pi)) { fs::remove(f, e); return nullptr; } CloseHandle(pi.hThread); return pi.hProcess;
}
