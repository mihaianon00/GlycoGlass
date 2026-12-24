// SPDX-License-Identifier: GPL-3.0-only
#include "ui/panel.h"
#include <format>
#include "core/format_ro.h"
#include <windowsx.h>
#include <algorithm>
#include <cmath>
void Ui::add(Hot h) { if (int(hots.size()) == focus) { auto r = h.r; c.stroke({r.x - 3, r.y - 3, r.w + 6, r.h + 6}, 12, 0xFFFFFFFF, 1.6f); } hots.push_back(std::move(h)); }
void Ui::text(const std::wstring& s, RectF r, float size, int weight, uint32_t col, Align h, bool wrap) { c.text(s, r, {size, col ? col : t.ink, weight, h, wrap ? Align::Left : Align::Center, false, wrap}); }
static void lit(Canvas& c, RectF r, float q, uint32_t a, uint32_t b) {  // culoarea comenzilor: puțin mai luminoasă sus
  using P = std::pair<float, uint32_t>; const P v[] = {{0.f, a}, {1.f, b}}; const float k = q * .5523f, x0 = r.x, y0 = r.y, x1 = r.x + r.w, y1 = r.y + r.h; c.shape(std::format("M{0} {2}H{1}C{3} {2} {4} {5} {4} {6}V{7}C{4} {8} {3} {9} {1} {9}H{0}C{10} {9} {11} {8} {11} {7}V{6}C{11} {5} {10} {2} {0} {2}Z", x0 + q, x1 - q, y0, x1 - q + k, x1, y0 + q - k, y0 + q, y1 - q, y1 - q + k, y1, x0 + q - k, x0), v, y0, y1);
}
void Ui::button(RectF r, const std::wstring& s, bool primary, std::function<void()> f) {
  float a = f ? 1.f : .4f; bool h0 = f && hot(); if (t.id == "flori") {  // butoane ca niște petale: roz spre liliac, rotunde de tot
    float q = r.h / 2; auto box = std::format("M{0} {1}H{2}C{3} {1} {3} {4} {2} {4}H{0}C{5} {4} {5} {1} {0} {1}Z", r.x + q, r.y, r.x + r.w - q, r.x + r.w + q * .33f, r.y + r.h, r.x - q * .33f); using P = std::pair<float, uint32_t>;
    const P on[] = {{0.f, with_alpha(h0 ? 0xE0508EFF : 0xCF3F7EFF, a)}, {1.f, with_alpha(h0 ? 0x9A62DEFF : 0x8A50CFFF, a)}}, off[] = {{0.f, with_alpha(h0 ? 0xFFE6F0FF : 0xFFF6FAFF, a)}, {1.f, with_alpha(h0 ? 0xF3DDFBFF : 0xFBE4F0FF, a)}}; c.shape(box, primary ? on : off, r.y, r.y + r.h); c.shape(box, 0, with_alpha(primary ? 0xFFFFFF90 : 0xE79AC0FF, a), 1.2f);
    TextStyle st{std::min(15.f, r.h * .4f), with_alpha(primary ? 0xFFFFFFFF : t.ink, a), 700, Align::Center}; while (st.size > 9 && c.measure(s, st) > r.w - 14) st.size *= .95f; c.text(s, r, st); if (f) { Hot h; h.name = s; h.r = r; h.click = std::move(f); add(std::move(h)); } return; }
  float rad = std::min(14.f, r.h / 2.6f); if (primary) { lit(c, r, rad, with_alpha(t.pick, a), with_alpha(t.pick2, a)); if (h0) c.fill(r, rad, 0xFFFFFF22); } else c.fill(r, rad, with_alpha(with_alpha(t.ink, h0 ? .26f : .16f), a)); TextStyle st{std::min(15.f, r.h * .4f), with_alpha(primary ? t.on_pick : t.ink, a), 700, Align::Center}; while (st.size > 9 && c.measure(s, st) > r.w - 12) st.size *= .95f; c.text(s, r, st);
  if (f) { Hot h; h.name = s; h.r = r; h.click = std::move(f); add(std::move(h)); }
}
void Ui::choice(RectF r, const std::wstring& s, bool on, std::function<void()> f) { button(r, s, on, std::move(f)); }
void Ui::area(RectF r, const std::wstring& n, std::function<void()> f) { Hot h; h.name = n; h.r = r; h.click = std::move(f); add(std::move(h)); }
void Ui::toggle(RectF r, const std::wstring& s, bool on, std::function<void(bool)> f, const std::wstring& name) {
  RectF k{r.x + r.w - 40, r.y + (r.h - 23) / 2, 40, 23}; c.text(s, {r.x, r.y, r.w - 48, r.h}, {14.5f, t.ink, 500}); if (on) { uint32_t rose = 0xCF3F7EFF; bool f0 = t.id == "flori"; lit(c, k, 11.5f, f0 ? rose : t.pick, f0 ? rose : t.pick2); } else c.fill(k, 11.5f, with_alpha(t.ink, .28f)); float x = on ? k.x + 28.5f : k.x + 11.5f, y = k.y + 11.5f; c.circle({x, y}, 8.6f, on ? t.on_pick : 0xFFFFFFFF);
  Hot h; h.name = name.empty() ? s : name; h.r = r; h.click = [f = std::move(f), on] { f(!on); }; add(std::move(h));
}
void Ui::slider(RectF r, const std::wstring& s, const std::wstring& shown, double v, double lo, double hi, double step, std::function<void(double, bool)> f) {
  c.text(s, {r.x, r.y, r.w - 60, 22}, {14, t.ink, 500}); c.text(shown, {r.x + r.w - 120, r.y, 120, 22}, {14, t.ink, 700, Align::Right}); float y = r.y + 33, k = float((std::clamp(v, lo, hi) - lo) / (hi - lo)); c.fill({r.x, y - 3, r.w, 6}, 3, with_alpha(t.ink, .22f)); c.fill({r.x, y - 3, std::max(6.f, r.w * k), 6}, 3, t.id == "flori" ? 0xCF3F7EFF : t.pick); c.circle({r.x + r.w * k, y}, 8, 0xFFFFFFFF);
  Hot h; h.name = s; h.r = {r.x, r.y + 20, r.w, 26}; h.kind = Slide; h.slide = std::move(f); h.lo = lo; h.hi = hi; h.step = step; h.val = v; add(std::move(h));
}
void Ui::field(RectF r, const std::wstring& label, const std::string& v, bool pass, const std::wstring& hint, std::function<void(std::string)> f) {
  c.text(label, {r.x, r.y, r.w, 22}, {14, t.ink, 600}); RectF b{r.x, r.y + 26, r.w, 40}; c.fill(b, 12, with_alpha(t.ink, .13f)); c.stroke(b, 12, with_alpha(t.ink, .25f), 1); bool e = v.empty() || pass; c.text(e ? hint : wide(v), {b.x + 14, b.y, b.w - 28, b.h}, {14.5f, e ? with_alpha(t.ink, .62f) : t.ink, 500});
  Hot h; h.name = label; h.r = b; h.kind = Field; h.text = std::move(f); if (!pass) h.initial = v; h.password = pass; add(std::move(h));
}
bool Ui::press(const std::wstring& n) { for (auto& h : hots) if (h.kind == Click && h.name == n) { auto f = h.click; f(); return true; } return false; }
bool Ui::slide(const std::wstring& n, double v) { for (auto& h : hots) if (h.kind == Slide && h.name == n) { auto f = h.slide; f(v, true); return true; } return false; }
bool Ui::type(const std::wstring& n, const std::string& v) { for (auto& h : hots) if (h.kind == Field && h.name == n) { auto f = h.text; f(v); return true; } return false; }

void Panel::open(const wchar_t* title, RectI px, float s, Theme t, std::vector<uint32_t> bg, Build b, std::function<void()> esc) { open(title, px, s, std::move(t), std::move(bg), std::move(b), std::move(esc), {}); }
static bool in(RectI r, POINT p) { return p.x >= r.x && p.y >= r.y && p.x < r.x + r.w && p.y < r.y + r.h; }
bool press_outside(POINT p, RectI panel, RectI anchor) { return !in(panel, p) && !in(anchor, p); }
static constexpr UINT_PTR kAway = 77;  // merge numai cât e deschisă o fereastră care se închide singură
static bool pressed() { bool any = false; for (int k : {VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_ESCAPE}) any |= (GetAsyncKeyState(k) & 0x8001) != 0; return any; }
bool Panel::busy() const { return drag_ >= 0 || moving_; }
void Panel::place(RectI px, std::vector<uint32_t> bg, BYTE alpha) { rc_ = px; bg_ = std::move(bg); alpha_ = alpha; refresh(); }
void Panel::open(const wchar_t* title, RectI px, float s, Theme t, std::vector<uint32_t> bg, Build b, std::function<void()> esc, Opt o) {
  close(); o_ = std::move(o); hover_ = -1; inside_ = false; alpha_ = 255; rc_ = px; s_ = s; t_ = std::move(t); bg_ = std::move(bg); build_ = std::move(b); esc_ = std::move(esc); focus_ = drag_ = -1; moving_ = false;
  if (w_.create(title, WS_EX_TOPMOST | (o_.focus ? 0 : WS_EX_NOACTIVATE), px, [this](HWND h, UINT m, WPARAM w, LPARAM l) { return msg(h, m, w, l); })) { refresh(); ShowWindow(w_.hwnd(), o_.focus ? SW_SHOW : SW_SHOWNOACTIVATE); if (o_.focus) SetForegroundWindow(w_.hwnd()); if (o_.light) { pressed(); held_ = true; SetTimer(w_.hwnd(), kAway, 40, nullptr); } }
}
void Panel::close() { end_edit(false); w_.destroy(); bg_ = {}; hots_.clear(); if (font_) DeleteObject(font_); if (brush_) DeleteObject(brush_); font_ = nullptr; brush_ = nullptr; }
void Panel::refresh() {
  if (!is_open()) return; Canvas c(rc_.w, rc_.h, s_, t_.font, bg_.size() == size_t(rc_.w) * rc_.h ? bg_.data() : nullptr); if (bg_.empty()) c.fill({0, 0, c.w(), c.h()}, t_.radius, 0x0E1826FA);
  Ui u(c, t_, focus_, hover_); build_(u); hots_ = std::move(u.hots); w_.present(c, {rc_.x, rc_.y}, alpha_);
}
void Panel::run(Ui::Hot h, double fx, bool done) {
  if (h.kind == Ui::Click) h.click(); else if (h.kind == Ui::Slide) { double v = h.lo + std::clamp(fx, 0.0, 1.0) * (h.hi - h.lo); h.slide(std::clamp(std::round(v / h.step) * h.step, h.lo, h.hi), done); } else { edit(h); return; }
  refresh();
}
std::optional<LRESULT> Panel::msg(HWND h, UINT m, WPARAM w, LPARAM l) {
  float x = GET_X_LPARAM(l) / s_, y = GET_Y_LPARAM(l) / s_; auto hit = [&] { for (int i = int(hots_.size()); i-- > 0;) { auto& r = hots_[i].r; if (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) return i; } return -1; };
  auto frac = [&] { auto& r = hots_[drag_].r; return double((x - r.x) / r.w); };
  switch (m) {
    case WM_LBUTTONDOWN: { end_edit(true); focus_ = -1; int i = hit(); SetCapture(h); if (i < 0) { moving_ = o_.movable; GetCursorPos(&grab_); grab_.x -= rc_.x; grab_.y -= rc_.y; return 0; } drag_ = i; GetCursorPos(&grab_); if (hots_[i].kind == Ui::Slide) run(hots_[i], frac(), false); return 0; }
    case WM_MOUSEACTIVATE: if (!o_.focus) return MA_NOACTIVATE; return {};
    case WM_MOUSELEAVE: inside_ = false; if (hover_ >= 0) { hover_ = -1; refresh(); } if (o_.hover) o_.hover(false); return 0;
    case WM_MOUSEWHEEL: if (o_.wheel) { auto f = o_.wheel; f(GET_WHEEL_DELTA_WPARAM(w)); } return 0;
    case WM_RBUTTONUP: { int i = hit(); if (i >= 0 && hots_[i].right) { auto f = hots_[i].right; f(); refresh(); } else if (o_.right) { POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)}; ClientToScreen(h, &p); auto f = o_.right; f(p); } return 0; }
    case WM_TIMER: if (w == kAway) { bool now = pressed(); if (!now) held_ = false; else if (!held_) { held_ = true; POINT p; GetCursorPos(&p); if ((GetAsyncKeyState(VK_ESCAPE) & 0x8000) || press_outside(p, rc_, o_.anchor)) PostMessageW(h, WM_CLOSE, 0, 0); } } return 0;
    case WM_ACTIVATE: if (LOWORD(w) == WA_INACTIVE && o_.light && HWND(l) != box_) PostMessageW(h, WM_CLOSE, 0, 0); return {};
    case WM_MOUSEMOVE: if (!inside_) { inside_ = true; TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0}; TrackMouseEvent(&t); if (o_.hover) { auto f = o_.hover; f(true); if (!IsWindow(h)) return 0; } } if (drag_ < 0 && !moving_) if (int i = hit(); i != hover_) { hover_ = i; refresh(); }
      SetCursor(LoadCursorW(nullptr, moving_ ? IDC_SIZEALL : hit() >= 0 ? IDC_HAND : IDC_ARROW)); if (moving_) { POINT p; GetCursorPos(&p); rc_.x = p.x - grab_.x; rc_.y = p.y - grab_.y; SetWindowPos(h, nullptr, rc_.x, rc_.y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE); } else if (drag_ >= 0 && drag_ < int(hots_.size())) { if (hots_[drag_].kind == Ui::Slide) run(hots_[drag_], frac(), false); else if (hots_[drag_].drag) { POINT p; GetCursorPos(&p); if (std::abs(p.x - grab_.x) + std::abs(p.y - grab_.y) > int(7 * s_)) { auto f = hots_[drag_].drag; drag_ = -1; ReleaseCapture(); f(); } } } return 0;
    case WM_LBUTTONUP: { ReleaseCapture(); moving_ = false; int i = drag_; if (i >= 0 && i < int(hots_.size())) { if (hots_[i].kind == Ui::Slide) { double f = frac(); drag_ = -1; run(hots_[i], f, true); } else { drag_ = -1; if (hit() == i) run(hots_[i], 0, true); } } drag_ = -1; return 0; }
    case WM_CAPTURECHANGED: if (HWND(l) != h) { moving_ = false; } return 0;
    case WM_SETCURSOR: return TRUE;
    case WM_KEYDOWN: {
      int n = int(hots_.size()); if (w == VK_ESCAPE) { auto f = esc_; if (f) f(); return 0; } if (w == VK_TAB && n) { focus_ = GetKeyState(VK_SHIFT) < 0 ? (focus_ <= 0 ? n - 1 : focus_ - 1) : (focus_ + 1) % n; refresh(); return 0; }
      if (focus_ >= 0 && focus_ < n) { auto& k = hots_[focus_]; if ((w == VK_RETURN || w == VK_SPACE) && k.kind != Ui::Slide) run(k, 0, true); else if ((w == VK_LEFT || w == VK_RIGHT) && k.kind == Ui::Slide) run(k, (k.val + (w == VK_LEFT ? -k.step : k.step) - k.lo) / (k.hi - k.lo), true); } return 0;
    }
    case WM_CTLCOLOREDIT: SetTextColor(HDC(w), RGB(255, 255, 255)); SetBkColor(HDC(w), RGB(34, 47, 62)); if (!brush_) brush_ = CreateSolidBrush(RGB(34, 47, 62)); return LRESULT(brush_);
    case WM_APP + 9: end_edit(true); return 0;
    case WM_CLOSE: { auto f = esc_; if (f) f(); return 0; }
  }
  return {};
}
// Câmpul de scris e unul Windows obișnuit, pus exact peste cel desenat.
static WNDPROC g_edit; static Panel* g_owner;
void Panel::edit(const Ui::Hot& h) {
  end_edit(true); field_ = h; int x = rc_.x + int((h.r.x + 10) * s_), y = rc_.y + int((h.r.y + 9) * s_), w = int((h.r.w - 20) * s_), hh = int((h.r.h - 16) * s_);
  box_ = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST, L"EDIT", wide(h.initial).c_str(), WS_POPUP | ES_AUTOHSCROLL | (h.password ? ES_PASSWORD : 0), x, y, w, hh, w_.hwnd(), nullptr, GetModuleHandleW(nullptr), nullptr); if (!box_) return;
  if (!font_) font_ = CreateFontW(-int(14.5f * s_), 0, 0, 0, 500, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, font_here(L"Segoe UI Variable Text")); SendMessageW(box_, WM_SETFONT, WPARAM(font_), 0); SendMessageW(box_, EM_SETLIMITTEXT, 500, 0); g_owner = this; g_edit = WNDPROC(SetWindowLongPtrW(box_, GWLP_WNDPROC, LONG_PTR(edit_proc))); SendMessageW(box_, EM_SETSEL, 0, -1); ShowWindow(box_, SW_SHOW); SetFocus(box_);
}
void Panel::write_in_first() { for (auto& h : hots_) if (h.kind == Ui::Field) { edit(Ui::Hot(h)); return; } }
void Panel::end_edit(bool keep) {
  if (!box_) return; HWND b = box_; box_ = nullptr; std::wstring t(size_t(GetWindowTextLengthW(b)) + 1, 0); t.resize(GetWindowTextW(b, t.data(), int(t.size()))); SetWindowLongPtrW(b, GWLP_WNDPROC, LONG_PTR(g_edit)); if (field_.password) SetWindowTextW(b, L""); DestroyWindow(b); auto f = std::move(field_.text); auto v = narrow(t); bool changed = v != field_.initial; field_ = {};
  if (keep && f && changed) { f(v); refresh(); } SecureZeroMemory(t.data(), t.size() * 2); SecureZeroMemory(v.data(), v.size());
}
LRESULT CALLBACK Panel::edit_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_KEYDOWN && (w == VK_RETURN || w == VK_TAB || w == VK_ESCAPE)) { auto* p = g_owner; auto go = w == VK_RETURN ? p->field_.enter : nullptr; SetForegroundWindow(p->w_.hwnd()); p->end_edit(w != VK_ESCAPE); if (go) go(); return 0; }
  if (m == WM_KEYDOWN && w == 'A' && GetKeyState(VK_CONTROL) < 0) { SendMessageW(h, EM_SETSEL, 0, -1); return 0; }
  if (m == WM_CHAR && (w == VK_RETURN || w == VK_TAB || w == VK_ESCAPE || w == 1)) return 0;
  if (m == WM_KILLFOCUS) { auto r = CallWindowProcW(g_edit, h, m, w, l); PostMessageW(g_owner->w_.hwnd(), WM_APP + 9, 0, 0); return r; }
  return CallWindowProcW(g_edit, h, m, w, l);
}
