#pragma once
#include "canvas.h"
#include "scene.h"

// The whole app except the window: what you've typed, what it means, and how to draw it.
class App {
 public:
  void type(char letter);         // a digit, a minus sign or a decimal point
  void erase();                   // remove the last character
  void next_box(int step = 1);    // Tab, or -1 for Shift-Tab
  void click(int x, int y);       // in canvas pixels
  void tick();                    // move the picture forward one frame
  void finish_moving();           // jump to the end of the thaw
  bool redraw(Canvas& canvas) const;  // draw only if the picture has changed. True if it did.
  // Is anything left to move, with someone there to see it? If not, the window stops its timer to save power.
  bool moving() const { return visible && awake > 0 && !still; }
  void draw(Canvas& canvas) const;

  std::string answer() const;     // the big line
  std::string note() const;       // the small line under it

  bool still = false;             // less movement, for people who ask their Mac for that
  bool visible = true;            // false while the window is minimized or fully covered
  Scene scene;                    // what the picture shows right now

 private:
  bool read(int box, double& value) const;  // a box's number, or false if there isn't one yet
  Scene goal() const;  // what the picture is moving toward

  bool quadratic = false;  // which calculator is showing
  int box = 0;  // the box you're typing in: 0 is Fahrenheit, 1 to 3 are a, b and c
  std::string typed[4] = {"14", "1", "-3", "2"};  // what's in each box, starting with examples

  static const int LIVELY = 150;  // the picture keeps moving for ten seconds after a key or click, then rests
  int awake = LIVELY;             // how many frames of that are left
};
