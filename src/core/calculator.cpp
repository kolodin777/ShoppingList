#include "calculator.h"
std::optional<double> calculate(double a, char op, double b) {
  switch (op) {
  case '+':
    return a + b;
  case '-':
    return a - b;
  case '*':
    return a * b;
  case '/':
    if (b != 0)
      return a / b;
  }
  return std::nullopt;
}
