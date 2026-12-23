// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/geometry.h"
#include <cstdint>
#include <filesystem>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
struct Pt { float x, y; };
enum class Align { Left, Center, Right };
struct TextStyle { float size = 14; uint32_t color = 0xFFFFFFFF; int weight = 400; Align h = Align::Left; Align v = Align::Center; bool strike = false, wrap = false; const wchar_t* font = nullptr; };
// Desen pe memorie obișnuită, fără placă video. Coordonatele sunt logice (96 dpi); culorile 0xRRGGBBAA.
class Canvas {
 public:
  Canvas(int w_px, int h_px, float scale, std::wstring font, const uint32_t* background = nullptr);  // fundal BGRA premultiplicat
  ~Canvas();
  float w() const, h() const, scale() const; int pw() const, ph() const;
  void fill(RectF, float radius, uint32_t); void stroke(RectF, float radius, uint32_t, float width, bool dashed = false);
  void circle(Pt, float r, uint32_t); void ring(Pt, float r, uint32_t, float width);
  void line(Pt, Pt, uint32_t, float width, bool dashed = false); void path(std::span<const Pt>, uint32_t, float width);
  void image(Canvas&, Pt at);  // lipește alt desen, la aceeași scară
  void picture(const uint32_t* px, int w, int h, RectF to, float opacity = 1, float radius = 0);  // BGRA premultiplicat, întins cu margini fine
  void arc(Pt, float r, float from, float part, uint32_t, float width);  // from și part: fracțiuni de cerc, de sus, în sensul acelor de ceas
  void glyph(wchar_t, RectF, float size, uint32_t);                      // semn din fontul de iconițe al Windows, centrat
  void clip(RectF); void unclip();
  void shape(std::string_view svg, uint32_t fill, uint32_t stroke = 0, float width = 0);  // drum scris ca în SVG: M L H V Q T C Z, mari sau mici
  using Stops = std::span<const std::pair<float, uint32_t>>; void ball(Pt, float r, Stops, Pt light = {0, 0}, float reach = 1);  // cerc cu culori din centru spre margine; light: unde cade lumina, în fracțiuni de rază
  void shape(std::string_view svg, Stops, float y0, float y1); void rim(Pt, float r, Stops, float width);  // culorile curg de sus în jos
  void ellipse(Pt, float rx, float ry, uint32_t); void vertical(RectF, std::span<const std::pair<float, uint32_t>> stops); void glow(Pt, float r, uint32_t center);  // culori care se topesc: de sus în jos, din centru spre margine
  void push(Pt at, float scale = 1, float degrees = 0); void pop();  // mută, mărește și rotește tot ce urmează
  void text(const std::wstring&, RectF, const TextStyle&); float measure(const std::wstring&, const TextStyle&, float max_w = 10000, float* height = nullptr);
  std::vector<uint32_t> pixels();  // termină desenul
  void read(void* dst, int stride);
 private:
  struct Impl; std::unique_ptr<Impl> p_;
};
const wchar_t* font_here(const std::wstring& name);  // Windows 10 nu are fonturile noi: întoarce ce are laptopul acesta și seamănă cel mai mult
int canvas_idle();  // de câte milisecunde n-a mai desenat nimeni; -1 = memoria e deja dată înapoi
void rest_canvas();  // dă înapoi memoria strânsă de Windows pentru desen; se cheamă când nu mai desenăm o vreme
bool save_png(const std::filesystem::path&, std::span<const uint32_t> px, int w, int h);
bool save_jpg(const std::filesystem::path&, std::span<const uint32_t> px, int w, int h, float quality = .95f);
void draw_arrow(Canvas&, Pt center, float size, int trend, uint32_t color);  // trend: ordinea din enum Trend; Unknown nu desenează nimic
inline uint32_t with_alpha(uint32_t c, float a) { return (c & 0xFFFFFF00) | uint32_t((c & 255) * a); }
