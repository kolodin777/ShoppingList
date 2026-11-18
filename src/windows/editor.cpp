#include "editor.h"
bool editItem(QWidget *parent, Item &x) {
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
  count.setButtonSymbols(QAbstractSpinBox::NoButtons);
  count.setAlignment(Qt::AlignCenter);
  auto quantity = new QHBoxLayout;
  quantity->setSpacing(6);
  QPushButton minus("−"), plus("+");
  for (auto button : {&minus, &plus}) {
    button->setAutoDefault(false);
    button->setFixedSize(38, 36);
    button->setAutoRepeat(true);
    button->setCursor(Qt::PointingHandCursor);
    button->setObjectName("step");
  }
  minus.setAccessibleName("Уменьшить количество");
  plus.setAccessibleName("Увеличить количество");
  QObject::connect(&minus, &QPushButton::clicked, &count, &QSpinBox::stepDown);
  QObject::connect(&plus, &QPushButton::clicked, &count, &QSpinBox::stepUp);
  auto limits = [&] {
    minus.setEnabled(count.value() > count.minimum());
    plus.setEnabled(count.value() < count.maximum());
  };
  QObject::connect(&count, &QSpinBox::valueChanged, limits);
  limits();
  quantity->addWidget(&minus);
  quantity->addWidget(&count, 1);
  quantity->addWidget(&plus);
  form.addRow("Количество", quantity);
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
  form.setContentsMargins(20, 20, 20, 20);
  form.setSpacing(12);
  d.setMinimumWidth(390);
  save->setDefault(true);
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
