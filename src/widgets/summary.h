#pragma once
#include "models/items.h"
class Summary : public QWidget {
public:
  int total = 0, done = 0;
  Summary();
  void paintEvent(QPaintEvent *) override;
};
