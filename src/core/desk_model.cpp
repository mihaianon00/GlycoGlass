// SPDX-License-Identifier: GPL-3.0-only
#include "core/desk_model.h"
#include "core/files_model.h"
#include "core/format_ro.h"
#include <windows.h>
#include <algorithm>
#include <cmath>
DeskGroup desk_group(const std::wstring& t, bool folder) {
  if (t.starts_with(L"::")) return DeskGroup::System; if (folder) return DeskGroup::Folder; auto dot = t.rfind(L'.'); auto e = dot == t.npos ? std::wstring() : t.substr(dot); for (auto& c : e) c = towlower(c); if (e == L".lnk" || e == L".url" || e == L".appref-ms") return DeskGroup::App;
  switch (kind_of(t, false)) { case FileKind::App: return DeskGroup::App; case FileKind::Image: case FileKind::Video: return DeskGroup::Picture; case FileKind::Text: case FileKind::Pdf: case FileKind::Doc: case FileKind::Sheet: case FileKind::Slides: return DeskGroup::Doc; default: return DeskGroup::Other; }
}
std::string pack_desk(const std::vector<DeskItem>& v) { std::string s; for (auto& i : v) if ((i.name + i.target).find_first_of(L"\t\r\n") == std::wstring::npos && !i.target.empty()) s += std::to_string(int(i.group)) + "\t" + std::to_string(i.x) + "\t" + std::to_string(i.y) + "\t" + narrow(i.name) + "\t" + narrow(i.target) + "\n"; return s; }
std::vector<DeskItem> unpack_desk(const std::string& s) {
  std::vector<DeskItem> v; for (size_t at = 0; at < s.size();) { auto end = s.find('\n', at); if (end == s.npos) break; auto l = s.substr(at, end - at); at = end + 1; std::vector<std::string> f; size_t p = 0; for (size_t t; (t = l.find('\t', p)) != l.npos; p = t + 1) f.push_back(l.substr(p, t - p)); f.push_back(l.substr(p));
    if (f.size() != 5 || f[4].empty()) continue; int g = atoi(f[0].c_str()); if (g < 0 || g > int(DeskGroup::Other)) continue; v.push_back({wide(f[3]), wide(f[4]), DeskGroup(g), atoi(f[1].c_str()), atoi(f[2].c_str())}); if (v.size() >= 2000) break; } return v;
}
static bool by_name(const DeskItem& a, const DeskItem& b) { return CompareStringEx(LOCALE_NAME_USER_DEFAULT, LINGUISTIC_IGNORECASE | SORT_DIGITSASNUMBERS, a.name.c_str(), -1, b.name.c_str(), -1, nullptr, nullptr, 0) == CSTR_LESS_THAN; }
void order_desk(std::vector<DeskItem>& v, DeskOrder o) {
  auto rank = [](const DeskItem& i) { return i.target == kPcItem ? 0 : i.target == kBinItem ? 1 : 2; };
  std::stable_sort(v.begin(), v.end(), [&](auto& a, auto& b) { if (o == DeskOrder::Windows) return a.x / 40 != b.x / 40 ? a.x < b.x : a.y < b.y; if (o == DeskOrder::Groups && a.group != b.group) return a.group < b.group; if (o == DeskOrder::Groups && rank(a) != rank(b)) return rank(a) < rank(b); return by_name(a, b); });
}
DeskPlace desk_place(const DeskSettings& d, const Theme& t) { if (d.place != DeskPlace::Theme) return d.place; return !layout_key(t).empty() ? DeskPlace::Bottom : t.id == "flori" ? DeskPlace::Sides : t.id == "jungla" ? DeskPlace::Left : DeskPlace::Right; }
std::vector<DeskCell> desk_cells(RectF a, const std::vector<RectF>& busy, float cw, float ch, DeskPlace place) {
  std::vector<DeskCell> v; if (cw < 10 || ch < 10 || a.w < cw || a.h < ch) return v; int cols = int(a.w / cw), rows = int(a.h / ch); float vgap = (a.h - rows * ch) / 2; auto clear = [&](RectF r) { return std::none_of(busy.begin(), busy.end(), [&](auto& b) { return r.x < b.x + b.w && r.x + r.w > b.x && r.y < b.y + b.h && r.y + r.h > b.y; }); };
  // Pe laturi: coloane de sus în jos, începând de la margine, cât e liber până la mijloc. La început de coloană se coboară sub ce e deja acolo.
  int half = cols / 2; auto column = [&](bool right, int k) { std::vector<DeskCell> c; float x = right ? a.x + a.w - (k + 1) * cw : a.x + k * cw; for (float y = a.y + vgap; y + ch <= a.y + a.h + .5f;) { RectF r{x, y, cw, ch}; if (clear(r)) { c.push_back({r, right ? 0 : 1}); y += ch; } else y += 8; } return c; };
  auto side = [&](bool right, int k) { auto c = column(right, k); bool ok = c.size() >= 2; if (ok) v.insert(v.end(), c.begin(), c.end()); return ok; };
  auto bottom = [&] { for (int k = 0; k < rows; ++k) { float y = a.y + a.h - (k + 1) * ch, x0 = a.x + (a.w - cols * cw) / 2; std::vector<DeskCell> c; for (int i = 0; i < cols; ++i) if (RectF r{x0 + i * cw, y, cw, ch}; clear(r)) c.push_back({r, 2 + k}); if (int(c.size()) < std::max(2, cols / 2)) break; v.insert(v.end(), c.begin(), c.end()); } };
  bool r = true, l = true; switch (place) {
    case DeskPlace::Bottom: bottom(); if (v.empty()) for (int k = 0; k < half; ++k) { r = r && side(true, k); l = l && side(false, k); } break;
    case DeskPlace::Sides: for (int k = 0; k < half && (r || l); ++k) { r = r && side(true, k); l = l && side(false, k); } break;
    case DeskPlace::Left: for (int k = 0; k < half && l; ++k) l = side(false, k); for (int k = 0; k < half && r; ++k) r = side(true, k); break;
    default: for (int k = 0; k < half && r; ++k) r = side(true, k); for (int k = 0; k < half && l; ++k) l = side(false, k); break; }
  if (v.empty()) bottom(); return v;
}
void split_sides(std::vector<DeskCell>& v, int n) { std::vector<DeskCell> r, l, out; for (auto& c : v) (c.block == 0 ? r : l).push_back(c); if (n <= 0 || n >= int(v.size()) || r.empty() || l.empty()) n = int(v.size()); size_t a = std::min(r.size(), size_t(std::max((n + 1) / 2, n - int(l.size())))), b = std::min(l.size(), size_t(n) - a); out.insert(out.end(), r.begin(), r.begin() + a); out.insert(out.end(), l.begin(), l.begin() + b); out.insert(out.end(), r.begin() + a, r.end()); out.insert(out.end(), l.begin() + b, l.end()); v = std::move(out); }
std::vector<DeskCell> wing_cells(const std::vector<DeskCell>& all, int n, float mid) {
  std::vector<DeskCell> side[2], out; for (auto& c : all) side[c.block == 0].push_back(c); int cap[2] = {int(side[0].size()), int(side[1].size())}, k[2]; n = std::min(std::max(0, n), cap[0] + cap[1]); k[0] = std::min(cap[0], std::max((n + 1) / 2, n - cap[1])); k[1] = n - k[0]; float top = -1; int rows0 = 0;
  for (int b : {0, 1}) { auto& s = side[b]; if (!k[b]) continue; std::vector<float> xs; for (auto& c : s) if (std::find(xs.begin(), xs.end(), c.r.x) == xs.end()) xs.push_back(c.r.x); std::sort(xs.begin(), xs.end()); float w = s[0].r.w, h = s[0].r.h, y0 = -1e9f, y1 = 1e9f; int most = 1000; for (float x : xs) { float a = 1e9f, z = -1e9f; int m = 0; for (auto& c : s) if (c.r.x == x) { a = std::min(a, c.r.y); z = std::max(z, c.r.y + h); ++m; } y0 = std::max(y0, a); y1 = std::min(y1, z); most = std::min(most, m); }
    int cols = int(xs.size()), rows = std::min((k[b] + cols - 1) / cols, std::max(1, most)); float y = std::clamp(mid - rows * h / 2, y0, std::max(y0, y1 - rows * h)); if (b == 1 && rows == rows0 && top >= y0 && top + rows * h <= y1 + .5f) y = top; if (b == 0) { top = y; rows0 = rows; } for (int i = 0; i < std::min(k[b], rows * cols); ++i) out.push_back({{xs[size_t(i % cols)], y + float(i / cols) * h, w, h}, b == 1 ? 0 : 1}); }
  return out;
}
int desk_pages(int n, int cells) { return n <= cells ? 1 : cells < 2 ? 1 : (n + cells - 2) / (cells - 1); }
DeskPage desk_page(int n, int cells, int page) { if (n <= cells) return {0, n, 0}; if (cells < 2) return {0, 0, n}; int all = desk_pages(n, cells); page = ((page % all) + all) % all; int per = cells - 1, first = page * per, count = std::min(per, n - first); return {first, count, n - count}; }
std::vector<DeskItem> moved_items(const std::vector<DeskItem>& before, const std::vector<DeskItem>& now) { std::vector<DeskItem> v; for (auto& b : before) for (auto& n : now) if (n.target == b.target) { if (n.x != b.x || n.y != b.y) v.push_back(b); break; } return v; }
