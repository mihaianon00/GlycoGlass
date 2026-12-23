// SPDX-License-Identifier: GPL-3.0-only
#include "core/screen_fit.h"
#include "core/edit_ops.h"
#include <algorithm>
#include <cmath>
RectI wide_band(RectI a) { int w = a.h * 21 / 10; return a.w > w && a.h > 0 ? RectI{a.x + (a.w - w) / 2, a.y, w, a.h} : a; }
static std::string name_of(RectI a) { return std::to_string(a.w) + "x" + std::to_string(a.h); }
bool fit_screen(Settings& s, RectI a) {
  if (a.w < 300 || a.h < 300) return false; RectI was{0, 0, s.made_w, s.made_h}; if (was.w == a.w && was.h == a.h) return false; s.made_w = a.w; s.made_h = a.h; if (was.w <= 0 || was.h <= 0) return true;  // fișier de dinainte: așezarea lui e pentru ecranul de acum
  auto all = [&](auto f) { f(s.layout, s.widgets); for (auto& [k, v] : s.kept) f(k, v); }; auto& old = s.screens[name_of(was)]; old.clear(); all([&](const std::string& k, std::vector<Widget>& v) { for (auto& w : v) old[k + "/" + w.id] = w.rc; });
  static const std::map<std::string, RectI> none; auto q = s.screens.find(name_of(a)); auto& back = q == s.screens.end() ? none : q->second;
  all([&](const std::string& k, std::vector<Widget>& v) {
    auto from = make_layout(k, s.therapy, was), to = make_layout(k, s.therapy, a); for (auto& w : v) {
      auto by = [&](std::vector<Widget>& u) { return std::find_if(u.begin(), u.end(), [&](auto& x) { return x.id == w.id; }); }; auto d = by(from), n = by(to); bool known = d != from.end() && n != to.end(), put = known && d->rc == w.rc; if (known && d->pieces == w.pieces) w.pieces = n->pieces;  // piesele lui se potrivesc cu mărimea
      if (auto i = back.find(k + "/" + w.id); i != back.end()) { w.rc = keep_on_screen(i->second, a); continue; } if (put) { w.rc = n->rc; continue; } float cx = (w.rc.x + w.rc.w / 2.f) / float(was.w), cy = (w.rc.y + w.rc.h / 2.f) / float(was.h), z = std::min({1.f, float(a.w) / float(was.w) * 1.15f, float(a.h) / float(was.h) * 1.15f}); int W = int(std::lround(w.rc.w * z)), H = int(std::lround(w.rc.h * z)); w.rc = keep_on_screen({int(std::lround(cx * a.w - W / 2.f)), int(std::lround(cy * a.h - H / 2.f)), W, H}, a); } });  // mutat de om: rămâne în aceeași parte a ecranului
  while (s.screens.size() > 6) s.screens.erase(s.screens.begin()->first == name_of(was) ? std::next(s.screens.begin()) : s.screens.begin()); return true;
}
