// SPDX-License-Identifier: GPL-3.0-only
#include "ui/symbols.h"
void draw_symbol(Canvas& c, Sym s, RectF r, float z, uint32_t col, float w) {
  float k = z / 24; c.push({r.x + (r.w - z) / 2, r.y + (r.h - z) / 2}, k); w /= k < .1f ? 1 : k; w = w * k > 0 ? w : 1.8f; auto l = [&](const char* d) { c.shape(d, 0, col, w); };
  switch (s) {
    case Sym::Back: l("M14.5 5L7.5 12L14.5 19"); break; case Sym::Next: l("M9.5 5L16.5 12L9.5 19"); break;
    case Sym::Grid: for (float y : {4.f, 13.5f}) for (float x : {4.f, 13.5f}) c.stroke({x, y, 6.5f, 6.5f}, 1.6f, col, w); break;
    case Sym::List: for (float y : {6.f, 12.f, 18.f}) { c.circle({4.6f, y}, 1.35f, col); c.line({9, y}, {20.5f, y}, col, w); } break;
    case Sym::Search: c.ring({10.5f, 10.5f}, 6.2f, col, w); c.line({15.2f, 15.2f}, {20, 20}, col, w); break;
    case Sym::NewFolder: l("M3 18V7Q3 5 5 5H9L11 7.5H19Q21 7.5 21 9.5V18Q21 20 19 20H5Q3 20 3 18Z"); l("M12 10.800V16.800M9 13.800H15"); break;
    case Sym::Folder: l("M3 18V7Q3 5 5 5H9L11 7.5H19Q21 7.5 21 9.5V18Q21 20 19 20H5Q3 20 3 18Z"); break;
    case Sym::Home: l("M3.5 11.5L12 4L20.5 11.5M5.5 10V18.5Q5.5 20 7 20H17Q18.5 20 18.5 18.5V10"); l("M10 20V14.500H14V20"); break;
    case Sym::Desktop: c.stroke({3, 4, 18, 12.5f}, 2.2f, col, w); l("M12 16.500V20M8.500 20H15.500"); break;
    case Sym::Laptop: c.stroke({4.5f, 5, 15, 10.5f}, 1.8f, col, w); l("M2.5 19H21.5"); break;
    case Sym::Doc: l("M6 19V5Q6 3.500 7.500 3.500H13.500L18 8V19Q18 20.500 16.500 20.500H7.500Q6 20.500 6 19Z"); l("M13.500 3.500V8H18"); break;
    case Sym::Down: l("M12 4V14.500M7.500 10.500L12 15L16.500 10.500M4.500 16.500V18.500Q4.500 20 6 20H18Q19.500 20 19.500 18.500V16.500"); break;
    case Sym::Picture: c.stroke({3.5f, 4.5f, 17, 15}, 2.4f, col, w); c.circle({8.6f, 9.4f}, 1.6f, col); l("M4 17L9.500 12.500L12.500 15L16 11.500L20 15.500"); break;
    case Sym::Music: l("M9 17.500V6L19 4V15.500"); c.ring({6.7f, 17.5f}, 2.4f, col, w); c.ring({16.7f, 15.5f}, 2.4f, col, w); break;
    case Sym::Film: c.stroke({3.5f, 5, 17, 14}, 2.2f, col, w); l("M10 9V15L15.200 12Z"); break;
    case Sym::Disc: c.stroke({3.5f, 13, 17, 6.5f}, 1.8f, col, w); l("M4 13.500L6.500 5.500Q7 4.500 8 4.500H16Q17 4.500 17.500 5.500L20 13.500"); c.circle({17, 16.3f}, 1.1f, col); break;
    case Sym::Bin: l("M4.500 6.500H19.500M9.500 6.500V4.500H14.500V6.500M6 6.500L7 19Q7.100 20.500 8.500 20.500H15.500Q16.900 20.500 17 19L18 6.500M10.200 10V17M13.800 10V17"); break;
    case Sym::Drop: c.shape("M12 3C14.500 7.500 18 10.500 18 14.800Q18 20.500 12 20.500Q6 20.500 6 14.800C6 10.500 9.500 7.500 12 3Z", col); break;
    case Sym::Fork: l("M7 4V9Q7 11 9 11T11 9V4M9 4V20M16 20V4Q19 6 19 10T16 13"); break; case Sym::Bill: l("M6 4H18V20L15 18L12 20L9 18L6 20ZM9 8.500H15M9 12.500H15"); break; case Sym::School: l("M12 5L22 9.500L12 14L2 9.500ZM6 11.500V16.500Q12 20.500 18 16.500V11.500"); break; }
  c.pop();
}
