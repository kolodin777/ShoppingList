#pragma once
#include "models/items.h"
class Summary : public QWidget {
public:
  QString m_category;
  int m_total = 0, m_done = 0;
  Summary();
  void paintEvent(QPaintEvent *) override;
};

class Budget : public QWidget {
public:
  bool m_dollars = false;
  QString m_category;
  qint64 m_total = 0, m_paid = 0, m_listTotal = 0;
  Budget() {
    setMinimumHeight(94);
    setMinimumWidth(420);
  }
  void paintEvent(QPaintEvent *) override;
};
