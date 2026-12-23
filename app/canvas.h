#pragma once
#include <cstdint>
#include <string>
#include <vector>

// A small sheet of pixels. Everything in the app is drawn on this.
using Color = uint32_t;  // 0xRRGGBB

struct Canvas {
  static const int W = 320, H = 200;
  std::vector<Color> pixels = std::vector<Color>(W * H);

  void dot(int x, int y, Color c) {
    if (x >= 0 && y >= 0 && x < W && y < H) pixels[y * W + x] = c;
  }
  void box(int x, int y, int w, int h, Color c);
  void outline(int x, int y, int w, int h, Color c);
  void line(int x0, int y0, int x1, int y1, Color c);
  // Capital letters, numbers and a few signs. '*' draws a degree sign, '^' a small 2.
  void text(int x, int y, const std::string& words, Color c, int size = 1);
  static int text_width(const std::string& words, int size = 1) { return (int)words.size() * 6 * size - size; }
};
