#pragma once
#include "canvas.h"
#include "scene.h"

// The whole app except the window: what you've typed, what it means, and how to draw it.
class App {
 public:
  void type(char letter);         // a digit, a minus sign or a decimal point
  void erase();
  void next_box(int step = 1);    // Tab, or -1 for Shift-Tab
  void click(int x, int y);
  void tick();                    // move the picture forward one frame
  void finish_moving();           // jump to the end of the thaw
  void draw(Canvas& canvas) const;

  std::string answer() const;     // the big line
  std::string note() const;       // the small line under it

 private:
  bool read(int box, double& value) const;
  Scene goal() const;

  bool quadratic = false;
  int box = 0;  // the box you're typing in: 0 is Fahrenheit, 1 to 3 are a, b and c
  std::string typed[4] = {"14", "1", "-3", "2"};
  Scene scene;
};
