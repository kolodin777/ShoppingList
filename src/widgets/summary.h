#pragma once
#include "models/items.h"
class Summary : public QWidget {
public:
  int total = 0, done = 0;
  Summary();
  void paintEvent(QPaintEvent *) override;
};

class Budget : public QWidget {
public:
  bool dollars = false;
  qint64 total = 0, paid = 0;
  Budget() {
    setMinimumHeight(94);
    setMinimumWidth(420);
  }
  void paintEvent(QPaintEvent *) override;
};
