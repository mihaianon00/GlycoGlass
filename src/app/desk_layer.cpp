// SPDX-License-Identifier: GPL-3.0-only
#include "app/desk_layer.h"
#include "app/desktop_watch.h"
#include "app/file_ops.h"
#include "app/icon_styles.h"
#include "app/christmas.h"
#include "app/glass.h"
#include "app/hud_view.h"
#include "app/state_helper.h"
#include "core/season.h"
#include "core/strings_ro.h"
#include "ui/drop.h"
#include <shellapi.h>
#include <shlobj.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>
#include <format>
#include <fstream>
#include <thread>
namespace fs = std::filesystem;
static std::wstring key_of(const DeskItem& i) { return L"birou|" + i.target; }
static bool real_file(const DeskItem& i) { return !i.target.starts_with(L"::"); }
static fs::path desk_dir(REFKNOWNFOLDERID id) { PWSTR p = nullptr; fs::path r; if (SUCCEEDED(SHGetKnownFolderPath(id, 0, nullptr, &p))) r = p; CoTaskMemFree(p); return r; }
SIZE desk_cell(const DeskSettings& d) { return {d.icon + 58, d.icon + (d.names ? 46 : 18)}; }
std::vector<std::wstring> name_lines(Canvas& c, const std::wstring& s, float w, const TextStyle& t) {
  auto fits = [&](const std::wstring& x) { return c.measure(x, t) <= w; }; auto part = [&](size_t from, bool dots) { size_t lo = 0, hi = s.size() - from; while (lo < hi) { size_t m = (lo + hi + 1) / 2; if (fits(s.substr(from, m) + (dots ? L"…" : L""))) lo = m; else hi = m - 1; } return std::max<size_t>(1, lo); };
  if (s.empty() || fits(s)) return {s}; size_t n = part(0, false), cut = s.find_last_of(L" -_.", n); if (cut == s.npos || cut < n / 3) cut = n - 1; auto a = s.substr(0, cut + 1); while (!a.empty() && a.back() == L' ') a.pop_back(); size_t b = cut + 1; while (b < s.size() && s[b] == L' ') ++b; if (b >= s.size()) return {a}; auto rest = s.substr(b); if (fits(rest)) return {a, rest}; auto q = s.substr(b, part(b, true)); while (!q.empty() && q.back() == L' ') q.pop_back(); return {a, q + L"…"};
}
void draw_desk_cell(Canvas& c, RectF r, const std::wstring& name, const Picture& p, const Theme& t, float icon, bool names, bool hot, bool picked) {
  c.fill({r.x + 3, r.y + 1, r.w - 6, r.h - 2}, t.neon ? 3.f : 14.f, hot || picked ? with_alpha(t.bright ? 0xFFFFFFFF : t.ink, picked ? .30f : .17f) : 0x00000001); if (hot || picked) c.stroke({r.x + 3.5f, r.y + 1.5f, r.w - 7, r.h - 3}, t.neon ? 3.f : 14.f, with_alpha(t.neon ? t.accent : t.ink, .34f), 1); float z = hot ? icon + 3 : icon; draw_icon(c, p, {r.x + (r.w - z) / 2, r.y + 7 + (icon - z) / 2, z, z}); if (!names) return;
  TextStyle s{12.4f, t.ink, 620, Align::Center}; uint32_t shade = t.bright ? 0xFFF6FAFF : 0x02070FFF; float y = r.y + icon + 10, wide = 0; auto lines = name_lines(c, name, r.w - 13, s); for (auto& l : lines) wide = std::max(wide, c.measure(l, s)); RectF plate{r.x + (r.w - wide) / 2 - 5, y - 1, wide + 10, float(lines.size()) * 15.5f + 3}; c.fill(plate, t.neon ? 2.f : 7.f, with_alpha(shade, t.bright ? .50f : .40f));  // plăcuța: numele se citește și pe zăpadă
  for (auto& l : lines) { auto k = s; k.color = with_alpha(shade, .40f); for (auto [dx, dy] : {std::pair{0.f, 1.f}}) c.text(l, {r.x + 2 + dx, y + dy, r.w - 4, 16}, k); c.text(l, {r.x + 2, y, r.w - 4, 16}, s); y += 15.5f; }
}
std::vector<DeskItem> demo_desk(const Settings& s) {
  std::vector<DeskItem> v{{ro::kThisPc, kPcItem, DeskGroup::System}, {ro::kBinDir, kBinItem, DeskGroup::System}}; for (auto n : {T(L"Facturi", L"Bills"), T(L"Poze din vară", L"Summer photos"), T(L"Rețete", L"Recipes"), T(L"Școală", L"School")}) v.push_back({n, std::wstring(L"C:\\demo\\") + n, DeskGroup::Folder}); for (auto& p : s.bar.pins) if (!p.target.starts_with(L"shell:Recycle")) v.push_back({p.name, p.target, DeskGroup::App}); for (auto n : {T(L"Analize decembrie.pdf", L"Lab results December.pdf"), T(L"Jurnal glicemie.xlsx", L"Glucose log.xlsx"), T(L"Listă de cumpărături.txt", L"Shopping list.txt"), T(L"Meniul săptămânii.docx", L"Weekly menu.docx")}) v.push_back({n, std::wstring(L"C:\\demo\\") + n, DeskGroup::Doc}); return v;
}
DeskLayer::DeskLayer(const RunOptions& o, DeskEvents e) : opt_(o), ev_(std::move(e)), store_(o.dir / L"iconite"), icons_(o.demo.empty() ? 1 : 2) {
  sink_.create(L"", WS_EX_NOACTIVATE, {0, 0, 1, 1}, [this](HWND, UINT m, WPARAM w, LPARAM l) -> std::optional<LRESULT> { if (m == kItems) { std::unique_ptr<std::optional<DeskRead>> r(reinterpret_cast<std::optional<DeskRead>*>(l)); reading_ = false; if (*r) arrived(std::move(**r)); if (std::exchange(again_, false)) refresh(); return 0; } if (m == kTurn) { turn(int(w)); return 0; } if (m == WM_TIMER && w == kFade) { fade_ = std::min(255, fade_ + 34); for (auto& [id, b] : blocks_) b->w.shift({b->rc.x, b->rc.y}, BYTE(fade_)); if (fade_ >= 255) KillTimer(sink_.hwnd(), kFade); return 0; } if (m == WM_TIMER && w == kPics) { if (take()) for (auto& [id, b] : blocks_) draw(*b); return 0; } return {}; });
}
void DeskLayer::close() { if (std::exchange(closed_, true)) return; menu_.close(); if (icons_.hidden_by_us()) { icons_.restore(); put_back(); } for (auto& [id, b] : blocks_) stop_drops(b->w.hwnd()); blocks_.clear(); sink_.destroy(); for (auto h : helpers_) CloseHandle(h); helpers_.clear(); }
uint64_t DeskLayer::stamp() const { uint64_t n = 7; static const fs::path a = desk_dir(FOLDERID_Desktop), b = desk_dir(FOLDERID_PublicDesktop); for (auto& p : {a, b}) { WIN32_FILE_ATTRIBUTE_DATA d{}; GetFileAttributesExW(p.c_str(), GetFileExInfoStandard, &d); n = n * 1099511628211ull ^ (uint64_t(d.ftLastWriteTime.dwHighDateTime) << 32 | d.ftLastWriteTime.dwLowDateTime); } return n; }
void DeskLayer::refresh() {
  if (closed_) return; if (opt_.mock()) { arrived({demo_desk(set_), false}); return; } if (reading_.exchange(true)) { again_ = true; return; } stamp_ = stamp(); std::thread([h = sink_.hwnd()] { auto* r = new std::optional<DeskRead>(ask_desk()); if (!PostMessageW(h, kItems, 0, LPARAM(r))) delete r; }).detach();
}
void DeskLayer::arrived(DeskRead r) {
  if (closed_ || (!set_.desk.on && !set_.desk.hide && !set_.desk.button)) return;  // răspuns întârziat: între timp s-a trecut la Windows
  if (may() && r.placed && !icons_.hidden_by_us()) { std::ofstream f(opt_.dir / L"birou-windows.txt", std::ios::binary | std::ios::trunc); f << desk_stamp(monitor_at({0, 0}), scale_at({0, 0})) << "\n" << pack_desk(r.items); }  // locurile din Windows, înainte să le ascundem
  bool same = have_ && r.items.size() == all_.size() && std::equal(all_.begin(), all_.end(), r.items.begin(), [](auto& a, auto& b) { return a.name == b.name && a.target == b.target; }); all_ = std::move(r.items); have_ = true; if (!same) asked_.clear(); layout(); windows_icons();
}
void DeskLayer::windows_icons() { if (!may()) return; if (set_.desk.hide && have_) icons_.hide(); else if (icons_.hidden_by_us()) { icons_.restore(); put_back(); } }
void DeskLayer::put_back() {  // nimic nu s-a mișcat în mod obișnuit; dacă totuși Windows a rearanjat ceva, revine la loc
  auto f = opt_.dir / L"birou-windows.txt"; std::ifstream i(f, std::ios::binary); std::string head; if (!std::getline(i, head) || head != desk_stamp(monitor_at({0, 0}), scale_at({0, 0}))) return; i.close(); wchar_t e[MAX_PATH]; GetModuleFileNameW(nullptr, e, MAX_PATH); auto c = L"\"" + std::wstring(e) + L"\" --stare aseaza \"" + f.wstring() + L"\""; STARTUPINFOW si{sizeof si}; PROCESS_INFORMATION pi{}; if (CreateProcessW(e, c.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) { CloseHandle(pi.hThread); CloseHandle(pi.hProcess); }
}
void DeskLayer::set(const Settings& s, RectF area, std::vector<RectF> busy) {
  if (closed_) return; set_ = s; area_ = area; busy_ = std::move(busy); s_ = scale_at({0, 0}); if (!s.desk.button) ext_ = lift_ = false; if (s.desk.on || s.desk.hide || s.desk.button) { if (!have_) { refresh(); if (!have_) return; } } else have_ = false; layout(); windows_icons();
}
void DeskLayer::expand(bool on, bool lifted) { if (closed_ || (on == ext_ && lifted == lift_)) return; ext_ = on && set_.desk.button; lift_ = ext_ && lifted; page_ = 0; layout(true); if (ext_ && !opt_.mock() && stamp() != stamp_) refresh(); }
void DeskLayer::recolor() { if (closed_) return; dressed_.clear(); for (auto& [id, b] : blocks_) b->glass.clear(); if (have_) layout(true); }  // alte culori: se desenează din nou, dar iconițele Windows rămân ascunse tot timpul
void DeskLayer::tick() { if (closed_) return; if (!have_) { if (set_.desk.on || set_.desk.hide || set_.desk.button) refresh(); return; }  /* o citire care nu a mers se încearcă din nou */ if (may() && set_.desk.hide) icons_.hide(); if (!opt_.mock() && stamp() != stamp_) refresh(); }
std::string DeskLayer::own_for(const DeskItem& i) const { if (!set_.look.tiles) return {}; if (i.target == kBinItem) return "cos"; if (i.target == kPcItem) return "laptop"; if (i.group == DeskGroup::Folder) return tinted("dosar", theme_of(set_).id); return {}; }
Picture DeskLayer::dress(const DeskItem&, const Picture& p) const { auto t = theme_of(set_); return style_icon(p, icon_style(set_, t), px_, t); }
void DeskLayer::load() {
  auto t = theme_of(set_); auto st = icon_style(set_, t); std::vector<IconWant> v; for (int k = 0; k < page_info_.count; ++k) { auto& i = items_[size_t(page_info_.first + k)]; auto key = key_of(i); if (!asked_.emplace(key, true).second) continue; if (auto o = own_for(i); !o.empty()) { pics_[key] = own_icon_as(o, st, t); continue; } if (auto p = store_.get(key, real_file(i) ? i.target : L"", px_); !p.empty()) { pics_[key] = dress(i, p); continue; } v.push_back({key, i.target}); }
  if (v.empty()) return; if (HANDLE h = ask_icons(store_, px_, v)) helpers_.push_back(h); SetTimer(sink_.hwnd(), kPics, 200, nullptr);
}
bool DeskLayer::take() {
  std::erase_if(helpers_, [](HANDLE h) { if (WaitForSingleObject(h, 0) == WAIT_TIMEOUT) return false; CloseHandle(h); return true; }); bool last = helpers_.empty(), any = false; auto t = theme_of(set_); for (int k = 0; k < page_info_.count; ++k) { auto& i = items_[size_t(page_info_.first + k)]; auto key = key_of(i); if (pics_.count(key)) continue; auto p = store_.get(key, L"", px_); if (!p.empty()) pics_[key] = dress(i, p); else if (last) pics_[key] = own_icon_as(i.group == DeskGroup::App ? "lansator" : "hartie", icon_style(set_, t), t); else continue; any = true; }
  if (last) KillTimer(sink_.hwnd(), kPics); return any;
}
void DeskLayer::layout(bool force) {
  auto t = theme_of(set_); bool plate = ext_ && !set_.desk.on; if (plate != plate_) { plate_ = plate; force = true; } auto place = plate && set_.desk.place == DeskPlace::Theme ? DeskPlace::Bottom : desk_place(set_.desk, t); items_.clear(); std::vector<DeskCell> cells; SIZE z{}; auto with = [&](int icon) { auto d = set_.desk; d.icon = icon; z = desk_cell(d); icon_ = icon; return desk_cells(area_, busy_, float(z.cx), float(z.cy), place); };
  icon_ = set_.desk.icon; if ((set_.desk.on || ext_) && have_) { items_ = all_; order_desk(items_, set_.desk.order); cells = with(icon_); int n = int(items_.size()); if (n > int(cells.size())) { int want = icon_; bool ok = false; for (int k = want - 2; k >= std::max(34, want - 14) && !ok; k -= 2) { cells = with(k); ok = n <= int(cells.size()); } if (!ok) cells = with(want); } if (place == DeskPlace::Sides) { if (plate) cells = wing_cells(cells, n, area_.y + area_.h / 2); else split_sides(cells, n); } }  // puțin mai mici, numai dacă așa încap toate
  int px = icon_step(int(float(icon_) * s_ + .5f)); auto dress_as = t.id + char('0' + int(icon_style(set_, t))); if (px != px_ || dress_as != dressed_) { px_ = px; dressed_ = dress_as; pics_.clear(); asked_.clear(); force = true; }
  cells_ = int(cells.size()); if (page_ >= desk_pages(int(items_.size()), cells_)) page_ = 0; page_info_ = desk_page(int(items_.size()), cells_, page_);
  std::wstring sig = std::format(L"{}|{}|{}|{}|{}|", s_, z.cx, z.cy, page_, plate); for (auto& c : cells) sig += std::format(L"{:.0f},{:.0f};", c.r.x, c.r.y); for (auto& i : items_) sig += i.name + L"|" + i.target + L"|"; if (sig == sig_ && !force) return; sig_ = sig;
  std::map<int, std::vector<std::pair<RectF, int>>> want; int n = page_info_.count + (page_info_.left > 0 && !cells.empty() ? 1 : 0); for (int k = 0; k < n && k < int(cells.size()); ++k) want[cells[size_t(k)].block].push_back({cells[size_t(k)].r, k < page_info_.count ? page_info_.first + k : -1}); std::erase_if(blocks_, [&](auto& b) { if (want.count(b.first)) return false; stop_drops(b.second->w.hwnd()); return true; }); load();
  for (auto& [id, v] : want) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; for (auto& [r, k] : v) { x0 = std::min(x0, r.x); y0 = std::min(y0, r.y); x1 = std::max(x1, r.x + r.w); y1 = std::max(y1, r.y + r.h); } auto& b = blocks_[id]; if (plate) { x0 -= 6; y0 -= 4; x1 += 6; y1 += 4; } bool fresh = !b; if (fresh) b = std::make_unique<Block>(); b->glass.clear(); b->rc = {int(x0 * s_), int(y0 * s_), int(std::ceil((x1 - x0) * s_)), int(std::ceil((y1 - y0) * s_))}; b->v.clear(); for (auto& [r, k] : v) b->v.push_back({{r.x - x0, r.y - y0, r.w, r.h}, k}); b->hot = -1;
    if (fresh) { b->w.create(L"Birou", WS_EX_NOACTIVATE, b->rc, [this, i = id](HWND h, UINT m, WPARAM w, LPARAM l) { return msg(i, h, m, w, l); }); auto* q = b.get(); accept_drops(b->w.hwnd(), {[this, q](POINT p) { RECT r; GetWindowRect(q->w.hwnd(), &r); int k = at(*q, MAKELPARAM(p.x - r.left, p.y - r.top)); if (k != q->hot) { q->hot = k; draw(*q); } return !dragging_ || (k >= 0 && q->v[size_t(k)].item >= 0 && items_[size_t(q->v[size_t(k)].item)].group == DeskGroup::Folder); }, [this, q] { q->hot = -1; draw(*q); }, [this, q](POINT p, std::vector<std::wstring> f) { RECT r; GetWindowRect(q->w.hwnd(), &r); int k = at(*q, MAKELPARAM(p.x - r.left, p.y - r.top)); dropped(k < 0 ? -1 : q->v[size_t(k)].item, std::move(f)); }}); }
    draw(*b); if (fresh) { if (plate) { fade_ = 0; b->w.shift({b->rc.x, b->rc.y}, 0); SetTimer(sink_.hwnd(), kFade, 15, nullptr); } b->w.show(true); } }
  level();
}
void DeskLayer::draw(Block& b) {
  if (!b.w.hwnd()) return; auto t = theme_of(set_); if (plate_ && b.glass.empty()) { b.glass = panel_glass(b.rc, std::min(t.radius, 26.f), t, s_); Canvas g(b.rc.w, b.rc.h, s_, t.font, b.glass.data()); RectF all{0, 0, g.w(), g.h()}; if (t.winter) draw_cap(g, all, 7, 5); if (t.falls > 1) draw_sprig(g, all, t); b.glass = g.pixels(); } Canvas c(b.rc.w, b.rc.h, s_, t.font, plate_ ? b.glass.data() : nullptr); static const Picture none; for (size_t k = 0; k < b.v.size(); ++k) { auto& s = b.v[k]; bool hot = int(k) == b.hot; if (s.item < 0) { draw_desk_cell(c, s.r, std::format(L"{} ({})", ro::kMoreIcons, page_info_.left), own_icon_as("altele", set_.look.tiles ? icon_style(set_, t) : IconStyle::Glass, t), t, float(icon_), true, hot, false); continue; } auto& i = items_[size_t(s.item)]; auto p = pics_.find(key_of(i)); draw_desk_cell(c, s.r, i.name, p == pics_.end() ? none : p->second, t, float(icon_), set_.desk.names, hot, i.target == picked_); } b.w.present(c, {b.rc.x, b.rc.y});
}
void DeskLayer::level() {  // sub toate ferestrele și sub widgeturi; numai la „Arată desktopul” ne ridicăm
  constexpr UINT f = SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE; for (auto& [id, b] : blocks_) { HWND h = b->w.hwnd(); if (!h) continue; if (lift_) { SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, f); continue; } raised_ = under_desktop(h); bool top = (GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0; if (raised_) { if (!top) SetWindowPos(h, HWND_TOPMOST, 0, 0, 0, 0, f); } else { if (top) SetWindowPos(h, HWND_NOTOPMOST, 0, 0, 0, 0, f); SetWindowPos(h, HWND_BOTTOM, 0, 0, 0, 0, f); } }
}
int DeskLayer::at(const Block& b, LPARAM l) const { float x = float(GET_X_LPARAM(l)) / s_, y = float(GET_Y_LPARAM(l)) / s_; for (size_t i = 0; i < b.v.size(); ++i) { auto& r = b.v[i].r; if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) return int(i); } return -1; }
void DeskLayer::turn(int by) { int all = desk_pages(int(items_.size()), cells_); if (page_info_.left <= 0) return; page_ = ((page_ + by) % std::max(1, all) + std::max(1, all)) % std::max(1, all); layout(); }
void DeskLayer::dropped(int item, std::vector<std::wstring> f) {
  if (opt_.mock()) return; fs::path to = item >= 0 && size_t(item) < items_.size() && items_[size_t(item)].group == DeskGroup::Folder ? fs::path(items_[size_t(item)].target) : desk_dir(FOLDERID_Desktop); std::erase_if(f, [&](auto& x) { return fs::path(x).parent_path() == to || fs::path(x) == to; }); if (f.empty() || to.empty()) return; transfer(sink_.hwnd(), f, to, same_disc(f[0], to)); refresh();
}
void DeskLayer::menu(int k, POINT p) {
  auto i = items_[size_t(k)]; std::vector<MenuRow> r{{i.name, nullptr}, {ro::kOpenApp, [this, i] { ev_.open(i); }, 0xE8A7}}; if (real_file(i)) { r.push_back({ro::kShowInFiles, [this, i] { ev_.reveal(i); }, 0xE8B7}); if (i.group == DeskGroup::App) r.push_back({ro::kPin, [this, i] { ev_.pin(i); }, 0xE718}); if (!opt_.mock()) r.push_back({ro::kToBin, [this, i] { to_bin(sink_.hwnd(), {i.target}); refresh(); }, 0xE74D, false, false, true}); }
  if (i.target == kBinItem) r.push_back({ro::kEmptyBin, [this] { if (!opt_.mock()) SHEmptyRecycleBinW(sink_.hwnd(), nullptr, 0); }, 0xE74D}); r.push_back({L"", nullptr, 0, false, true}); r.push_back({ro::kPickTheme, ev_.themes, 0xE790}); r.push_back({ro::kDeskSettings, ev_.settings, 0xE713}); r.push_back({ro::kToWindows, ev_.windows, 0xE7F4}); open_menu(menu_, p, theme_of(set_), std::move(r), nullptr, BarSide::Bottom);
}
std::optional<LRESULT> DeskLayer::msg(int id, HWND h, UINT m, WPARAM w, LPARAM l) {
  auto f = blocks_.find(id); if (f == blocks_.end() || !f->second) return {}; auto& b = *f->second; auto item = [&](int k) { return k >= 0 && size_t(k) < b.v.size() ? b.v[size_t(k)].item : -2; };
  switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE; case WM_CLOSE: return 0;
    case WM_WINDOWPOSCHANGING: if (!raised_ && !lift_) { auto* p = reinterpret_cast<WINDOWPOS*>(l); if (!(p->flags & SWP_NOZORDER) && p->hwndInsertAfter != HWND_NOTOPMOST) p->hwndInsertAfter = HWND_BOTTOM; } return 0;
    case WM_SETCURSOR: SetCursor(LoadCursorW(nullptr, IDC_ARROW)); return TRUE;
    case WM_MOUSEMOVE: {
      if (!b.in) { b.in = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); } int k = at(b, l); if (k != b.hot) { b.hot = k; draw(b); } if (!down_ || !(w & MK_LBUTTON) || press_ < 0) return 0; POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; if (std::abs(p.x - from_.x) + std::abs(p.y - from_.y) < int(6 * s_)) return 0; down_ = open_ = false; if (opt_.mock()) return 0; auto i = items_[size_t(press_)]; if (!real_file(i)) return 0; dragging_ = true; drag_out(h, {i.target}); dragging_ = false; refresh(); return 0; }
    case WM_MOUSELEAVE: b.in = false; b.hot = -1; picked_.clear(); draw(b); return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: { int k = item(at(b, l)); down_ = true; press_ = k; open_ = m == WM_LBUTTONDBLCLK || set_.desk.one_click || plate_; from_ = {GET_X_LPARAM(l), GET_Y_LPARAM(l)}; picked_ = k >= 0 ? items_[size_t(k)].target : L""; draw(b); return 0; }
    case WM_LBUTTONUP: { if (!std::exchange(down_, false)) return 0; int k = item(at(b, l)); if (k != press_) return 0; if (k == -1) { PostMessageW(sink_.hwnd(), kTurn, 1, 0); return 0; } if (k >= 0 && std::exchange(open_, false)) { auto i = items_[size_t(k)]; picked_.clear(); draw(b); ev_.open(i); } return 0; }
    case WM_RBUTTONUP: { int k = item(at(b, l)); if (k >= 0) { POINT p; GetCursorPos(&p); menu(k, p); } return 0; }
    case WM_MOUSEWHEEL: PostMessageW(sink_.hwnd(), kTurn, WPARAM(GET_WHEEL_DELTA_WPARAM(w) < 0 ? 1 : -1), 0); return 0; }  // prin mesaj: pagina nouă poate închide chiar fereastra apăsată
  return {};
}
