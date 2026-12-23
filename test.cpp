#include "calculators.h"
#include <cmath>
#include <iostream>

int failures = 0;

void check(bool passed, const char* name) {
  std::cout << (passed ? "PASS  " : "FAIL  ") << name << "\n";
  if (!passed) failures++;
}

// Computers round decimals, so compare with a little room.
bool close(double a, double b) {
  return std::abs(a - b) < 0.0001;
}

int main() {
  check(close(to_celsius(212), 100), "212 F is 100 C");
  check(close(to_celsius(32), 0), "32 F is 0 C");

  Roots two = solve_quadratic(1, -3, 2);
  check(two.count == 2, "1, -3, 2 has two answers");
  check(close(two.first, 2), "the first of those answers is 2");

  check(solve_quadratic(1, 2, 1).count == 1, "1, 2, 1 has one answer");

  Roots none = solve_quadratic(1, 2, 5);
  check(none.count == 0 && !std::isnan(none.first), "1, 2, 5 has no real answers, and no nan");

  // Decimals, where rounding used to give the wrong number of answers
  Roots tenths = solve_quadratic(.1, .6, .9);
  check(tenths.count == 1 && close(tenths.first, -3), ".1, .6, .9 has one answer, -3");
  Roots hundredths = solve_quadratic(1, 2.2, 1.21);
  check(hundredths.count == 1 && close(hundredths.first, -1.1), "1, 2.2, 1.21 has one answer, -1.1");
  check(solve_quadratic(1, -2, .999999).count == 2, "1, -2, .999999 still has two answers");
  check(solve_quadratic(1, -2, 1.000001).count == 0, "1, -2, 1.000001 still has none");

  // A tiny answer beside a huge one
  Roots mixed = solve_quadratic(1, -9999999, 1.23456);
  check(std::abs(mixed.second / 1.23456012e-7 - 1) < 1e-6, "1, -9999999, 1.23456 keeps its small answer");
  check(!std::signbit(solve_quadratic(-1, 0, 0).first), "-1, 0, 0 gives 0, not -0");
  check(solve_quadratic(1, -0.0, -4).first == 2, "1, -0, -4 lists 2 first, like 1, 0, -4");

  // 0 means success. Scripts stop on anything else.
  return failures;
}
