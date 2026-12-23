#include "calculators.h"
#include <cfloat>
#include <cmath>

double to_celsius(double fahrenheit) {
  return (fahrenheit - 32) / 1.8;
}

Roots solve_quadratic(double a, double b, double c) {
  b += 0.0;  // turns "-0" into "0", so the answers keep their order
  double discriminant = b*b - 4*a*c;

  // Computers can't store most decimals exactly, so a discriminant that should be 0 can
  // land a hair above or below it. Anything that close to 0 counts as 0.
  double rounding = 4 * DBL_EPSILON * (b*b + std::abs(4*a*c));
  if (std::abs(discriminant) <= rounding) {
    double only = -b / (2*a) + 0.0;  // adding 0.0 turns "-0" into "0"
    return {1, only, only};
  }
  if (discriminant < 0) return {};  // no real answers

  // Subtracting two nearly equal numbers loses digits. So find the answer that adds
  // instead, then get the other from it: the two answers multiply to c / a.
  double sum = -(b + std::copysign(std::sqrt(discriminant), b)) / 2;
  double adds = sum / a + 0.0, other = c / sum + 0.0;
  if (b < 0) return {2, adds, other};
  return {2, other, adds};
}
