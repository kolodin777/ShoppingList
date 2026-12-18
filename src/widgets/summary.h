#pragma once
#include "models/items.h"
class Summary : public QWidget {
public:
  QString category;
  int total = 0, done = 0;
  Summary();
  void paintEvent(QPaintEvent *) override;
};

class Budget : public QWidget {
public:
  bool dollars = false;
  QString category;
  qint64 total = 0, paid = 0, listTotal = 0;
  Budget() {
    setMinimumHeight(94);
    setMinimumWidth(420);
  }
  void paintEvent(QPaintEvent *) override;
};
