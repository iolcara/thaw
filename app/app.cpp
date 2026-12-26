// Handles typing and clicks, picks the words, and draws the control panel. scene.cpp draws the picture above it.
#include "app.h"
#include "../calculators.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

// The nearest whole number. The tiny nudge is for decimals: 41.9 F is 5.5 C, but computers get 5.4999999.
static std::string nearest(double value) { return std::to_string(std::llround(value + std::copysign(1e-9, value))); }

// The panel's colors, as 0xRRGGBB.
static const Color PANEL = 0x1a2430, FRAME = 0xb48a4a, PAPER = 0xf2e6c8, QUIET = 0xa9b4b8, FIELD = 0x0e151d, ACCENT = 0xe8b04a;

// A box on the screen: its left edge, top edge, width and height, in canvas pixels.
struct Rect {
  int x, y, w, h;
  bool holds(int px, int py) const { return px >= x && py >= y && px < x + w && py < y + h; }
};
static const Rect TABS[] = {{8, 129, 80, 15}, {92, 129, 68, 15}};
// Box 0 is Fahrenheit. Boxes 1 to 3 are a, b and c. Only one calculator shows at a time, so 0 and 1 can overlap.
static const Rect BOXES[] = {{8, 162, 74, 17}, {8, 162, 54, 17}, {68, 162, 54, 17}, {128, 162, 54, 17}};
static const char* LABELS[] = {"FAHRENHEIT", "A", "B", "C"};

// Ignores anything that wouldn't make a number, so the rest of the app never sees bad input.
// 8 characters is all that fits in the boxes for a, b and c.
void App::type(char letter) {
  std::string& text = typed[box];
  bool ok = (letter >= '0' && letter <= '9') || (letter == '-' && text.empty()) ||
            (letter == '.' && text.find('.') == std::string::npos);
  if (ok && text.size() < 8) text += letter;
  awake = LIVELY;
}

void App::erase() { if (!typed[box].empty()) typed[box].pop_back(); awake = LIVELY; }

// Goes around boxes 1, 2 and 3 in a loop. The + 3 keeps Shift-Tab from going below zero.
void App::next_box(int step) { if (quadratic) box = 1 + (box - 1 + step + 3) % 3; awake = LIVELY; }

void App::click(int x, int y) {
  awake = LIVELY;
  for (int i = 0; i < 2; i++)
    if (TABS[i].holds(x, y) && quadratic != (i == 1)) { quadratic = i == 1; box = quadratic ? 1 : 0; }
  // Only the boxes that are showing: 1 to 3 for quadratic, or just 0.
  for (int i = quadratic ? 1 : 0; i <= (quadratic ? 3 : 0); i++)
    if (BOXES[i].holds(x, y)) box = i;
}

// Gets a box's number. Returns false if there are no digits yet, such as an empty box or a lone minus sign.
bool App::read(int which, double& value) const {
  if (typed[which].find_first_of("0123456789") == std::string::npos) return false;
  value = std::strtod(typed[which].c_str(), nullptr);
  return true;
}

std::string App::answer() const {
  double a, b, c;
  if (!quadratic) return read(0, a) ? nearest(to_celsius(a)) + "*C" : "...";
  if (!read(1, a) || !read(2, b) || !read(3, c)) return "...";
  if (a == 0) return "A CAN'T BE 0";
  Roots roots = solve_quadratic(a, b, c);
  if (roots.count == 0) return "NO REAL ANSWERS";
  if (roots.count == 1) return "X = " + number(roots.first);
  return "X = " + number(roots.first) + ", " + number(roots.second);
}

std::string App::note() const {
  double a, b, c;
  if (!quadratic) {
    if (!read(0, a)) return "TYPE A TEMPERATURE";
    if (a < -459.67) return "COLDER THAN ANYTHING CAN GET";
    if (a < 32) return "BELOW FREEZING. THE SHIP IS STUCK.";
    if (a < 212) return "WATER IS LIQUID. THE SHIP CAN SAIL.";
    return "HOT ENOUGH TO BOIL THE SEA";
  }
  if (!read(1, a) || !read(2, b) || !read(3, c)) return "FILL IN A, B AND C";
  if (a == 0) return "THEN IT ISN'T A QUADRATIC";
  int count = solve_quadratic(a, b, c).count;
  return count == 0 ? "THE CURVE NEVER MEETS THE WATER" : count == 1 ? "THE CURVE TOUCHES THE WATER ONCE" : "THE CURVE CROSSES THE WATER TWICE";
}

// What the picture should look like once it stops changing. tick() moves toward this a little at a time.
Scene App::goal() const {
  Scene want;
  double f = 0;
  if (quadratic) {
    want.thaw = 1;
    want.curve = read(1, want.a) && read(2, want.b) && read(3, want.c) && want.a != 0;
  } else if (read(0, f)) {
    want.thaw = f >= 32;
    want.steam = f >= 212;
  } else {
    // No number yet, such as an empty box or a lone minus sign. Leave the ice as it is.
    want.thaw = scene.thaw > 0.5;
  }
  return want;
}

void App::tick() {
  if (still) { finish_moving(); return; }
  Scene want = goal();
  // Change by at most 0.06 a frame, so a full thaw takes about a second.
  auto toward = [](double now, double then) { return now + std::clamp(then - now, -0.06, 0.06); };
  want.thaw = toward(scene.thaw, want.thaw);
  want.steam = toward(scene.steam, want.steam);
  want.frame = scene.frame + moving();
  if (awake > 0) awake--;
  scene = want;
}

void App::finish_moving() { scene = goal(); }

// Draws on a spare sheet first, so the window only has to do its part when at least one pixel is different.
bool App::redraw(Canvas& canvas) const {
  static Canvas next;
  if (!visible) return false;
  draw(next);
  if (next.pixels == canvas.pixels) return false;
  canvas = next;
  return true;
}

void App::draw(Canvas& canvas) const {
  draw_scene(canvas, scene);
  // The panel, with a thin line along the top
  canvas.box(0, Scene::HEIGHT, Canvas::W, Canvas::H - Scene::HEIGHT, PANEL);
  canvas.box(0, Scene::HEIGHT, Canvas::W, 1, FRAME);

  // The two buttons. The chosen one is filled in.
  const char* names[] = {"TEMPERATURE", "QUADRATIC"};
  for (int i = 0; i < 2; i++) {
    bool on = quadratic == (i == 1);
    const Rect& t = TABS[i];
    if (on) canvas.box(t.x, t.y, t.w, t.h, FRAME); else canvas.outline(t.x, t.y, t.w, t.h, 0x56616b);
    canvas.text(t.x + 7, t.y + 4, names[i], on ? FIELD : QUIET);
  }

  // The typing boxes. The active one gets a bright border and a cursor.
  for (int i = quadratic ? 1 : 0; i <= (quadratic ? 3 : 0); i++) {
    const Rect& r = BOXES[i];
    canvas.text(r.x, r.y - 11, LABELS[i], QUIET);
    canvas.box(r.x, r.y, r.w, r.h, FIELD);
    canvas.outline(r.x, r.y, r.w, r.h, i == box ? ACCENT : 0x56616b);
    canvas.text(r.x + 4, r.y + 5, typed[i], PAPER);
    if (i == box) canvas.box(r.x + 4 + (int)typed[i].size() * 6, r.y + 4, 1, 9, ACCENT);
  }

  // The answer. In canvas text, '*' draws a degree sign and '^' a small 2.
  std::string big = answer();
  if (quadratic) {
    canvas.text(190, 152, "AX^+BX+C=0", QUIET);
    size_t comma = big.find(", ");
    if (big.size() > 21 && comma != std::string::npos) {  // too long for one line
      canvas.text(190, 162, big.substr(0, comma), ACCENT);
      canvas.text(190, 173, "X = " + big.substr(comma + 2), ACCENT);
    } else {
      canvas.text(190, 167, big, ACCENT);
    }
  } else {
    canvas.text(96, 151, "CELSIUS", QUIET);
    canvas.text(96, 163, big, ACCENT, 2);
  }
  canvas.text(8, 187, note(), PAPER);
}
