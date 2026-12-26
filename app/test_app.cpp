// Uses the app the way a person would, without opening a window.
#include "app.h"
#include <iostream>

int failures = 0;

void check(const std::string& got, const std::string& want) {
  std::cout << (got == want ? "PASS  " : "FAIL  ") << want << "\n";
  if (got != want) { std::cout << "      got " << got << "\n"; failures++; }
}

void check(bool passed, const char* name) {
  std::cout << (passed ? "PASS  " : "FAIL  ") << name << "\n";
  if (!passed) failures++;
}

// What the window does: move forward a frame, then draw only if something changed.
// "drawings" counts those, and "stale" notices if the window was ever left showing an old picture.
Canvas shown;
int drawings = 0;
bool stale = false;
void frame(App& app) {
  app.tick();
  if (app.redraw(shown)) drawings++;
  Canvas truth;
  app.draw(truth);
  if (app.visible && truth.pixels != shown.pixels) stale = true;
}

// Runs until the picture rests, and returns how many frames that took.
int rest(App& app) {
  int frames = 0;
  while (app.moving() && frames < 9999) { frame(app); frames++; }
  return frames;
}

void retype(App& app, const std::string& words) {
  for (int i = 0; i < 10; i++) app.erase();
  for (char letter : words) app.type(letter);
}

int main() {
  App app;
  check(app.answer(), "-10*C");
  retype(app, "212");    check(app.answer(), "100*C");
  check(app.note(), "HOT ENOUGH TO BOIL THE SEA");
  retype(app, "32");     check(app.answer(), "0*C");
  check(app.note(), "WATER IS LIQUID. THE SHIP CAN SAIL.");
  retype(app, "9x8.6.");  check(app.answer(), "37*C");  // letters and a second dot are ignored
  retype(app, "40");     check(app.answer(), "4*C");   // 4.44 rounds down
  retype(app, "41.9");   check(app.answer(), "6*C");   // 5.5 rounds up
  retype(app, "31.5");   check(app.answer(), "0*C");   // not "-0"
  retype(app, "99999999"); check(app.answer(), "55555537*C");  // every digit, not 5.55555E+07
  retype(app, "-500");   check(app.note(), "COLDER THAN ANYTHING CAN GET");
  retype(app, "-");      check(app.answer(), "...");

  app.click(100, 135);  // the QUADRATIC button
  check(app.answer(), "X = 2, 1");
  app.next_box(); retype(app, "2");
  app.next_box(); retype(app, "5");  check(app.answer(), "NO REAL ANSWERS");
  retype(app, "1");                  check(app.answer(), "X = -1");
  app.next_box(); retype(app, "0");  check(app.answer(), "A CAN'T BE 0");
  auto solve = [&](const char* a, const char* b, const char* c) {
    for (const char* t : {a, b, c}) { retype(app, t); app.next_box(); }
  };
  app.click(20, 170);  // the A box
  solve(".1", ".6", ".9");             check(app.answer(), "X = -3");
  check(app.note(), "THE CURVE TOUCHES THE WATER ONCE");
  solve("1", "2.2", "1.21");           check(app.answer(), "X = -1.1");
  solve("1", "-9999999", "1.23456");   check(app.answer(), "X = 1E+07, 1.23456E-07");
  solve("1", "-0", "-4");              check(app.answer(), "X = 2, -2");
  app.click(20, 135);  // back to TEMPERATURE
  check(app.answer(), "...");

  App idle;
  idle.finish_moving();
  check(rest(idle) == 150, "the picture moves for ten seconds after it opens, then rests");
  check(drawings > 100 && drawings <= 151, "the snow keeps falling until then");
  drawings = 0;
  for (int i = 0; i < 150; i++) frame(idle);
  check(drawings == 0, "at rest, there's nothing to draw");
  idle.type('x');       check(rest(idle) == 150, "any letter wakes it for ten more seconds");
  idle.erase();         check(rest(idle) == 150, "erasing wakes it");
  idle.next_box();      check(rest(idle) == 150, "Tab wakes it");
  idle.click(300, 50);  check(rest(idle) == 150, "a click anywhere wakes it");

  retype(idle, "212");
  for (int i = 0; i < 5; i++) frame(idle);
  double melted = idle.scene.thaw;
  idle.visible = false;
  drawings = 0;
  frame(idle);
  check(!idle.moving() && drawings == 0, "it stops drawing while hidden");
  retype(idle, "300");
  idle.visible = true;
  frame(idle);
  check(drawings == 1 && idle.moving(), "it catches up as soon as it can be seen");
  rest(idle);
  check(melted > 0 && melted < 1 && idle.scene.thaw == 1 && idle.scene.steam == 1, "the ice finishes melting before it rests");
  retype(idle, "0");
  rest(idle);
  check(idle.scene.thaw == 0 && idle.scene.steam == 0, "the sea finishes freezing before it rests");
  idle.click(100, 135); frame(idle); idle.next_box(); frame(idle); idle.type('5'); frame(idle); idle.erase(); frame(idle);
  check(!stale, "the window never shows an old picture");

  App calm;
  calm.still = true;
  retype(calm, "212");
  bool timer = calm.moving();
  frame(calm);
  check(!timer && calm.scene.thaw == 1 && calm.scene.frame == 0, "with Reduce motion, the picture jumps to the end and never needs a timer");

  // Draw a lot of odd inputs. This catches crashes.
  Canvas canvas;
  for (const char* t : {"", "-", ".", "-99999.9", "99999999", "0", "31.99"}) { retype(app, t); app.tick(); app.draw(canvas); }
  app.click(100, 135);
  for (const char* a : {"", "0", "1", "-1", "99999999", ".0000001"})
    for (const char* b : {"-", "0", "3", "-9999999"})
      for (const char* c : {".", "0", "-4", "99999999"}) {
        for (const char* t : {a, b, c}) { retype(app, t); app.next_box(); }
        app.finish_moving();
        app.draw(canvas);
      }
  std::cout << "PASS  drew 103 screens without crashing\n";
  return failures;
}
