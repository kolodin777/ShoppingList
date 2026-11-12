#include "core/calculator.h"
#include <iostream>
int main() {
  double a, b;
  char op;
  if (!(std::cin >> a >> op >> b))
    return 1;
  auto result = calculate(a, op, b);
  if (!result) {
    std::cerr << "Invalid operation or division by zero";
    return 2;
  }
  std::cout << *result;
}
