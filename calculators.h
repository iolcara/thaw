#pragma once

// The answers to a quadratic equation: how many there are, then the answers.
struct Roots {
  int count = 0;
  double first = 0;
  double second = 0;
};

double to_celsius(double fahrenheit);

// Solves a*x*x + b*x + c = 0. a can't be 0, and numbers past 1e100 can overflow.
Roots solve_quadratic(double a, double b, double c);
