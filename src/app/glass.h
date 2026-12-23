// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include "core/geometry.h"
#include "core/theme.h"
#include <cstdint>
#include <map>
#include <span>
#include <string>
#include <vector>
struct GlassStyle { float radius, edge, strength, blur, tint; float haze = 0; uint32_t color = 0x0E1E30; };  // pixeli; haze 0..1 = cât de mată e toată suprafața
GlassStyle glass_style(const std::string& kind, float radius_dip, float scale);  // clar, mat, contrast
GlassStyle themed(GlassStyle, const Theme&);  // culoarea temei peste fundal
GlassStyle readable(GlassStyle, std::span<const uint32_t> bg, float light = 110);  // întunecă sticla cât e nevoie ca textul alb să se citească
std::vector<uint32_t> make_glass(std::span<const uint32_t> bg, int w, int h, const GlassStyle&);  // BGRA premultiplicat; bg e decupajul din fundal
class Glass {  // același fundal pentru mai multe bucăți de sticlă, ca în bară: estomparea se face o singură dată
 public:
  Glass() = default; Glass(std::vector<uint32_t> bg, int w, int h, const GlassStyle&); bool empty() const { return bg_.empty(); } int w() const { return w_; } int h() const { return h_; }
  void draw(std::vector<uint32_t>& out, int out_w, int out_x, int out_y, int from_x, int from_y, int w, int h, float radius) const;
 private:
  std::vector<uint32_t> bg_, soft_; int w_ = 0, h_ = 0; GlassStyle s_{}; uint32_t lut_[3][256];
};
enum class Fit { Fill, Fit, Stretch, Center };
RectF wallpaper_source(RectF part, float mon_w, float mon_h, float img_w, float img_h, Fit);  // ce bucată din imagine se vede în „part”
std::vector<uint32_t> wallpaper_crop(RectI screen_px);  // citește fundalul Windows, decupează și eliberează imaginea mare
std::vector<uint32_t> wallpaper_view(RectI screen_px, int w, int h);  // aceeași bucată, micșorată la w×h
void pretend_wallpaper(const std::wstring& file);  // numai în demo: sticla se face după altă poză, fundalul Windows nu se atinge
void soften(std::vector<uint32_t>&, int w, int h, int radius);
std::vector<uint32_t> panel_glass(RectI screen_px, float radius_dip, const Theme&, float scale);  // sticlă mată și închisă, pentru panouri și meniuri
