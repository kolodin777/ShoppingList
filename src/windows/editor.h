#pragma once
#include "models/items.h"
class Keys : public QObject {
public:
  std::function<void()> m_remove, m_edit, m_toggle;
  bool eventFilter(QObject *, QEvent *e) override {
    if (e->type() != QEvent::KeyPress)
      return false;
    auto k = static_cast<QKeyEvent *>(e);
    switch (k->key()) {
    case Qt::Key_Delete:
      if (!k->isAutoRepeat())
        m_remove();
      return true;
    case Qt::Key_Return:
      m_edit();
      return true;
    case Qt::Key_Space:
      if (!k->isAutoRepeat())
        m_toggle();
      return true;
    default:
      return false;
    }
  }
};
bool editItem(QWidget *parent, Item &x);
