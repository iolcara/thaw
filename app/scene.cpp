// Paints the picture, back to front: sky, mountains, sea, ship, curve, then snow or steam.
// y = 0 is the top row, so a smaller y is higher up. Many numbers here are positions and
// sizes picked by eye. Change them freely and see how it looks.
#include "scene.h"
#include "../calculators.h"
#include <algorithm>
#include <cmath>
#include <cstdio>

static const int W = Canvas::W, SEA = Scene::SEA, BOTTOM = Scene::HEIGHT;

// Up to six digits. The "0.0" avoids "-0", and the E is a capital because the font has no small letters.
std::string number(double value) {
  char words[32];
  std::snprintf(words, sizeof words, "%.6g", value == 0 ? 0.0 : value);
  for (char& letter : words) if (letter == 'e') letter = 'E';
  return words;
}

// Blends two colors: t = 0 gives a, t = 1 gives b. Red, green and blue are blended separately.
static Color mix(Color a, Color b, double t) {
  Color out = 0;
  for (int shift : {16, 8, 0}) {
    int from = a >> shift & 255, to = b >> shift & 255;
    out |= (Color)(from + (to - from) * t) << shift;
  }
  return out;
}

// Old games faked extra colors by checkering two of them. This decides which one a pixel gets.
static bool dither(int x, int y, double amount) {
  static const int grid[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
  return amount * 16 > grid[y & 3][x & 3] + 0.5;
}

// The same "random" number every time for the same input, so the picture never jumps around.
// The big numbers have no meaning. They just stir the bits well.
static int scatter(int n) { unsigned x = n * 2654435761u; x ^= x >> 15; x *= 2246822519u; return (x ^ x >> 13) & 0xFFFF; }

static void draw_sky(Canvas& canvas, const Scene& s) {
  // Five colors from top to horizon, with four bands of dithering between them
  const Color cold[] = {0x1d2b41, 0x2c4059, 0x46607a, 0x738996, 0xb9a58c};
  const Color warm[] = {0x27405a, 0x45657a, 0x8a8f88, 0xc99a6b, 0xe8b878};
  for (int y = 0; y < SEA; y++) {
    double at = y * 4.0 / SEA;
    int band = std::min(3, (int)at);
    for (int x = 0; x < W; x++) {
      int i = band + dither(x, y, at - band);
      canvas.dot(x, y, mix(cold[i], warm[i], s.thaw));
    }
  }
  // Stars. Each blinks off now and then.
  for (int i = 0; i < 40; i++) {
    int x = scatter(i) % W, y = scatter(i + 99) % 40;
    if ((s.frame / 6 + i) % 9) canvas.dot(x, y, mix(0xd9dfe0, 0x8fa3ad, s.thaw));
  }
  int sun = 62 - (int)(s.thaw * 10);  // a low sun that climbs as the world warms
  for (int y = -11; y <= 11; y++)
    for (int x = -11; x <= 11; x++)
      if (x*x + y*y <= 125) canvas.dot(214 + x, sun + y, mix(0xd8c3a0, 0xf6d58e, s.thaw));
}

// The top edge of a mountain at column x: highest at the peak, sloping away, with some jagged noise.
static int ridge(int x, int peak, int top, double slope, int seed) {
  double jag = (scatter(x / 5 + seed) % 5) + 2 * std::sin(x * 0.21 + seed);
  return (int)(top + std::abs(x - peak) * slope + jag);
}

static void draw_mountains(Canvas& canvas, const Scene& s) {
  for (int x = 0; x < W; x++) {
    // Two pale mountains far away, then the big one in front
    int far = std::min(ridge(x, 262, 42, 0.42, 7), ridge(x, 20, 48, 0.40, 3));
    for (int y = far; y < SEA; y++) canvas.dot(x, y, mix(0x5b7186, 0x7d8a8c, s.thaw));
    int near = ridge(x, 128, 15, 0.72, 11);
    for (int y = near; y < SEA; y++) {
      bool lit = x > 128 + (y - 15) / 5 + scatter(y / 3) % 4;  // the sun is on the right
      // Snow covers everything above this row. It creeps uphill as the world warms.
      int snow_line = (int)(46 - s.thaw * 16) + scatter(x / 2 + 50) % 5 + (int)(4 * std::sin(x * 0.45));
      Color rock = lit ? 0x5a5f66 : 0x3a4350, snow = lit ? 0xe9e4d8 : 0x9fb0be;
      canvas.dot(x, y, y < snow_line ? snow : dither(x, y, (y - 50) / 60.0) ? 0x48535c : rock);
    }
  }
  // Pines along the shore
  for (int i = 0; i < 46; i++) {
    int x = 74 + i * 3 + scatter(i) % 3, tall = 5 + scatter(i + 20) % 7;
    // A tree is rows that get wider toward the bottom.
    for (int j = 0; j < tall; j++) canvas.box(x - j / 3, SEA - tall + j, j / 3 * 2 + 1, 1, 0x1f3038);
    if (s.thaw < 0.5) canvas.dot(x, SEA - tall, 0xcfd8dc);
  }
}

static void draw_sea(Canvas& canvas, const Scene& s) {
  for (int y = SEA; y < BOTTOM; y++)
    for (int x = 0; x < W; x++) {
      double deep = (y - SEA) / double(BOTTOM - SEA);
      Color water = dither(x, y, deep) ? 0x1c3a4a : 0x2f5a68;
      // Short dashes that drift sideways, with odd and even rows going opposite ways
      int wave = scatter(y * 7 + (x + s.frame / 3 * (y & 1 ? 1 : -1)) / 7) % 23;
      if (wave == 0) water = 0x5f8f96;
      if (std::abs(x - 214) < 5 + (y - SEA) / 3 && wave < 9) water = 0xd9b27a;  // sunlight on the water
      Color ice = dither(x, y, deep * 0.9) ? 0x8ba6b6 : 0xbccdd4;
      if (y == SEA) ice = 0xe4eaea;
      // The ice breaks up in plates. Each has a number from 0 to 99, and melts when the thaw passes it.
      int plate = scatter((x + y / 2) / 13 + (y - SEA) / 5 * 97) % 100;
      canvas.dot(x, y, plate >= s.thaw * 101 ? ice : water);
    }
  if (s.thaw < 0.5)  // cracks
    for (int i = 0; i < 9; i++) {
      int x = scatter(i + 300) % W, y = SEA + 6 + scatter(i + 400) % 34;
      canvas.line(x, y, x + 9, y + 2, 0x6f8c9f); canvas.line(x + 9, y + 2, x + 14, y, 0x6f8c9f);
    }
}

// An old galley with a curled stern, one square sail and a lantern.
static void draw_ship(Canvas& canvas, const Scene& s) {
  int bob = s.thaw > 0.9 && s.frame / 10 % 4 == 1 ? 1 : 0;
  // The hull's left end, near the deck. Everything on the ship is placed from here.
  int x0 = 22, y0 = SEA - 7 + bob;
  const Color dark = 0x2a2226, wood = 0x6b4632, light = 0x96653f, trim = 0xb5502f, sail = 0xe2d3b0, shade = 0xb9a682;
  for (int x = 0; x < 78; x++) {
    double t = x / 77.0;
    // t runs from 0 at the stern to 1 at the bow. The powers keep the middle flat and sweep the ends up.
    int top = y0 + (int)(4 - 12 * std::pow(std::abs(t - 0.55) * 1.9, 3.2));
    int keel = y0 + 14 - (int)(9 * std::pow(std::abs(t - 0.5) * 2, 4));
    for (int y = top; y <= keel; y++)
      canvas.dot(x0 + x, y, y == top ? light : y == top + 2 ? trim : y >= keel - 1 ? dark : (y - top) % 3 == 0 ? dark : wood);
  }
  // Curled stern on the left, ram and painted eye on the right
  const int curl[][2] = {{0,-9},{-1,-12},{-1,-15},{0,-18},{2,-20},{5,-21},{8,-20},{9,-18},{8,-16},{6,-16}};
  for (int i = 0; i < 9; i++) {
    canvas.line(x0 + curl[i][0], y0 + curl[i][1], x0 + curl[i+1][0], y0 + curl[i+1][1], light);
    canvas.line(x0 + curl[i][0] + 1, y0 + curl[i][1] + 1, x0 + curl[i+1][0] + 1, y0 + curl[i+1][1] + 1, wood);
  }
  canvas.box(x0 + 74, y0 + 8, 9, 2, 0xb48a4a);
  canvas.box(x0 + 68, y0 + 3, 4, 3, sail); canvas.box(x0 + 69, y0 + 4, 2, 1, dark);
  // Mast, yard, ropes and sail
  int mast = x0 + 42;
  canvas.box(mast, y0 - 45, 2, 48, dark);
  canvas.line(mast, y0 - 44, x0 + 8, y0 - 4, 0x4a3a34); canvas.line(mast + 1, y0 - 44, x0 + 74, y0 - 4, 0x4a3a34);
  canvas.box(mast - 19, y0 - 41, 40, 2, wood);
  for (int y = 0; y < 29; y++) {
    int bulge = (int)(3 * std::sin(y / 28.0 * 3.14));
    for (int x = -17 - bulge / 2; x < 19 + bulge; x++)
      canvas.dot(mast + x, y0 - 39 + y, (x + 40) % 9 == 0 || y > 25 || (x < -8 && dither(x + 40, y, 0.5)) ? shade : sail);
  }
  // The sail's mark: a sun rising from the sea
  for (int y = -5; y <= 5; y++) for (int x = -5; x <= 5; x++)
    if (x*x + y*y <= 27 && y < 1) canvas.dot(mast + 1 + x, y0 - 24 + y, trim);
  canvas.box(mast - 7, y0 - 22, 17, 1, trim); canvas.box(mast - 4, y0 - 20, 11, 1, trim);
  for (int i = 0; i < 9; i++)  // oars
    canvas.line(x0 + 14 + i * 6, y0 + 7, x0 + 9 + i * 6, y0 + 16, 0xa98256);
  canvas.box(x0 + 11, y0 - 17, 3, 4, s.frame / 4 % 5 ? 0xffd27a : 0xf0b050);  // lantern
  canvas.dot(x0 + 12, y0 - 18, dark);
  if (s.thaw < 0.5) {  // snow on board, ice against the hull
    canvas.box(mast - 19, y0 - 42, 40, 1, 0xeef2f0);
    for (int x = 4; x < 78; x++) canvas.dot(x0 + x, y0 + 14 + scatter(x) % 3, 0xe4eaea);
  } else {
    for (int x = -2; x < 84; x++) if ((x + s.frame / 5) % 5 < 3) canvas.dot(x0 + x, y0 + 15 - bob, 0x9fc0c0);
  }
}

// The curve is a string of stars. The sea is y = 0, so the answers are where it meets the water.
static void draw_curve(Canvas& canvas, const Scene& s) {
  // The view is always centered on the point where the curve turns, and zoomed to fit.
  const int left = 116, right = 314, middle = (left + right) / 2;
  Roots roots = solve_quadratic(s.a, s.b, s.c);
  double turn = -s.b / (2 * s.a);  // where the curve turns, and how high it is there
  double height = roots.count == 1 ? 0 : s.c - s.b * s.b / (4 * s.a);
  // How far the answers are from the turn. With no answers, it still gives a sensible zoom.
  double reach = height == 0 ? 1 : std::sqrt(std::abs(height / s.a));
  // 1.55 leaves room outside the answers. 30 puts the turn 30 pixels from the water.
  double per_pixel = reach * 1.55 / (middle - left);
  double up = 30 / (height == 0 ? std::abs(s.a) * reach * reach : std::abs(height));
  for (int x = left; x <= right; x += 2) {
    double from_turn = (x - middle) * per_pixel;
    int y = SEA - (int)std::lround((s.a * from_turn * from_turn + height) * up);
    if (y < 1 || y > BOTTOM - 2) continue;
    canvas.box(x - 1, y - 1, 3, 3, 0x14202c);
    canvas.box(x, y, 2, 2, y > SEA ? 0x9fd8d0 : 0xffe9b0);
  }
  // A buoy and a label at each answer
  for (int i = 0; i < roots.count; i++) {
    double root = i ? roots.second : roots.first;
    int x = middle + (int)std::lround((root - turn) / per_pixel);
    canvas.box(x - 4, SEA - 3, 9, 7, 0x14202c);
    canvas.box(x - 3, SEA - 2, 7, 5, 0xd8622f);
    canvas.box(x - 3, SEA, 7, 1, 0xf2e6c8);
    std::string label = number(root);
    // Keep the label inside the picture.
    int wide = Canvas::text_width(label), at = std::clamp(x - wide / 2, left, right - wide);
    canvas.box(at - 2, SEA + 7, wide + 4, 11, 0x14202c);
    canvas.text(at, SEA + 9, label, 0xf2e6c8);
  }
}

void draw_scene(Canvas& canvas, const Scene& s) {
  draw_sky(canvas, s);
  draw_mountains(canvas, s);
  draw_sea(canvas, s);
  draw_ship(canvas, s);
  if (s.curve) draw_curve(canvas, s);
  if (s.thaw < 0.5)
    // Falling snow. Flakes that leave the bottom come back at the top.
    for (int i = 0; i < 70; i++) {
      int fall = s.frame * (1 + i % 2) / 2;
      canvas.dot((scatter(i) + fall / 3) % W, (scatter(i + 500) + fall) % BOTTOM, 0xf2f5f3);
    }
  // Steam. Each puff rises 60 rows, shrinking and fading, then starts again.
  for (int i = 0; i < s.steam * 260; i++) {
    int rise = (scatter(i + 900) + s.frame) % 60;
    int x = scatter(i) % W + (int)(3 * std::sin((rise + i) * 0.2));
    canvas.box(x, BOTTOM - 14 - rise, 3 - rise / 25, 2, mix(0xf4efe4, 0xb9b4ac, rise / 60.0));
  }
}
