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
inline bool editItem(QWidget *parent, Item &x) {
  QDialog d(parent);
  d.setWindowTitle(x.name.isEmpty() ? "Новый товар" : "Изменить товар");
  QFormLayout form(&d);
  QLineEdit name(x.name), category(x.category);
  name.setMaxLength(100);
  category.setMaxLength(60);
  QSpinBox count;
  count.setRange(1, 99999);
  count.setValue(x.quantity);
  QCheckBox bought("Уже куплено");
  bought.setChecked(x.bought);
  form.addRow("Товар", &name);
  form.addRow("Категория", &category);
  form.addRow("Количество", &count);
  form.addRow(&bought);
  QDialogButtonBox buttons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
  auto save = buttons.button(QDialogButtonBox::Save);
  save->setText("Сохранить");
  buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");
  form.addRow(&buttons);
  auto check = [&] {
    save->setEnabled(!name.text().trimmed().isEmpty() &&
                     !category.text().trimmed().isEmpty());
  };
  QObject::connect(&name, &QLineEdit::textChanged, check);
  QObject::connect(&category, &QLineEdit::textChanged, check);
  check();
  QObject::connect(&buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  d.setMinimumWidth(350);
  QPropertyAnimation fade(&d, "windowOpacity");
  fade.setDuration(190);
  fade.setStartValue(0.15);
  fade.setEndValue(1.0);
  fade.start();
  if (!d.exec())
    return false;
  x = {name.text().trimmed(), category.text().trimmed(), count.value(),
       bought.isChecked()};
  return true;
}
