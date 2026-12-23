#include "calculators.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

double ask(const char* question) {
  double answer;
  std::cout << question;
  if (!(std::cin >> answer)) {
    std::cout << "\nThat isn't a number.\n";
    std::exit(1);
  }
  double size = std::abs(answer);
  if (answer != 0 && !(size >= 1e-100 && size <= 1e100)) {
    std::cout << "\nThat number is too big or too small.\n";
    std::exit(1);
  }
  return answer;
}

void temperature() {
  std::cout << to_celsius(ask("Fahrenheit: ")) << " degrees Celsius\n";
}

void quadratic() {
  double a = ask("a: ");
  double b = ask("b: ");
  double c = ask("c: ");
  if (a == 0) {
    std::cout << "Not a quadratic equation: a can't be 0.\n";
    return;
  }

  Roots roots = solve_quadratic(a, b, c);
  if (roots.count == 0) std::cout << "No real answers.\n";
  if (roots.count == 1) std::cout << "One answer: " << roots.first << "\n";
  if (roots.count == 2) std::cout << "Two answers: " << roots.first << " and " << roots.second << "\n";
}

int main() {
  double choice = ask("1 for temperature, 2 for quadratic: ");
  if (choice == 1) temperature();
  else if (choice == 2) quadratic();
  else std::cout << "Please pick 1 or 2.\n";
}
