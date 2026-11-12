#include "core/calculator.h"
int main() {
  return !(calculate(2, '+', 3) == 5 && calculate(5, '-', 2) == 3 &&
           calculate(4, '*', 2) == 8 && calculate(6, '/', 3) == 2 &&
           !calculate(1, '/', 0));
}
