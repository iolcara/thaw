#pragma once
#include "canvas.h"

// What the picture should show. app.cpp decides this and scene.cpp draws it.
struct Scene {
  static const int HEIGHT = 124, SEA = 82;  // the picture's height, and the row where the sea starts
  double thaw = 0;      // 0 is solid ice, 1 is open water
  double steam = 0;     // 0 is none, 1 is boiling
  bool curve = false;   // draw y = a*x*x + b*x + c, with the sea as y = 0
  double a = 0, b = 0, c = 0;
  int frame = 0;        // counts up while the picture is moving, for the snow and waves
};

void draw_scene(Canvas& canvas, const Scene& scene);
std::string number(double value);  // a number as text, for the picture and the panel
