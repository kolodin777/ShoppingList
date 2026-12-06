#include "models/items.h"
#include <iostream>

int main() {
  const Item milk{"Milk", "Food", 2, true, 8990};
  if (milk.amount() != 17980) {
    std::cerr << "Expected 17980 kopecks";
    return 1;
  }
  if (converted(milk.amount(), 90.0) != 200 ||
      converted(milk.amount(), 0) != milk.amount() ||
      converted(45, 90.0) != 1)
    return 2;
  const auto json = milk.json();
  if (json["priceKopecks"].toInt() != 8990 ||
      json["quantity"].toInt() != 2 || !json["bought"].toBool())
    return 3;
  const Item bulk{"Bulk", "Food", 99999, false, 99999999};
  if (bulk.amount() != 9999899900001LL)
    return 4;
  return 0;
}
