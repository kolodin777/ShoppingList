#pragma once
#include "models/items.h"
class Keys : public QObject {
public:
  std::function<void()> remove, edit, toggle;
  bool eventFilter(QObject *, QEvent *e) override {
    if (e->type() != QEvent::KeyPress)
      return false;
    auto k = static_cast<QKeyEvent *>(e);
    switch (k->key()) {
    case Qt::Key_Delete:
      if (!k->isAutoRepeat())
        remove();
      return true;
    case Qt::Key_Return:
      edit();
      return true;
    case Qt::Key_Space:
      if (!k->isAutoRepeat())
        toggle();
      return true;
    default:
      return false;
    }
  }
};
bool editItem(QWidget *parent, Item &x);
