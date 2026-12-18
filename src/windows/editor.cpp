#include "editor.h"
#include "core/constants.h"
bool editItem(QWidget *parent, Item &x) {
  QDialog d(parent);
  d.setWindowTitle(x.name.isEmpty() ? "Новый товар" : "Изменить товар");
  QFormLayout form(&d);
  QLineEdit name(x.name), category(x.category);
  name.setMaxLength(Limits::maxNameLength);
  category.setMaxLength(Limits::maxCategoryLength);
  QSpinBox count;
  count.setRange(1, Limits::maxQuantity);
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

  double rate = parent->property("displayRate").toDouble();
  QLineEdit price;
  price.setPlaceholderText("Например, 89,90");
  price.setValidator(new QRegularExpressionValidator(
      QRegularExpression("[0-9]{1,6}([.,][0-9]{0,2})?"), &price));
  if (x.price)
    price.setText(QString::number(x.price / double(Money::minorUnitsPerMajor), 'f', 2).replace('.', ','));
  form.addRow("Цена за шт., ₽", &price);
  QLabel subtotal;
  subtotal.setMinimumHeight(36);
  form.addRow(&subtotal);
  auto cents = [&] {
    auto parts = price.text().split(QRegularExpression("[.,]"));
    return parts.value(0).toInt() * Money::minorUnitsPerMajor +
           parts.value(1).leftJustified(2, '0').toInt();
  };
  form.addRow(&bought);
  QDialogButtonBox buttons(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
  auto save = buttons.button(QDialogButtonBox::Save);
  save->setText("Сохранить");
  buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");
  form.addRow(&buttons);
  auto check = [&] {
    int value = cents();
    subtotal.setStyleSheet(value > 0
                               ? "background:#daf5e9;color:#095741;border-"
                                 "radius:8px;padding:0 12px;font-weight:600;"
                               : "background:#fff1e7;color:#9a4016;border-"
                                 "radius:8px;padding:0 12px;");
    subtotal.setText(
        value > 0
            ? "Сумма    " + money(qint64(count.value()) * value) +
                  (rate > 0 ? "   ≈ " +
                                  money(converted(value, rate) * count.value(),
                                        true)
                            : QString())
            : (price.text().isEmpty() ? "Укажите цену за единицу"
                                      : "Цена должна быть больше нуля"));
    save->setEnabled(value > 0 && !name.text().trimmed().isEmpty() &&
                     !category.text().trimmed().isEmpty());
  };
  QObject::connect(&name, &QLineEdit::textChanged, check);
  QObject::connect(&category, &QLineEdit::textChanged, check);
  QObject::connect(&price, &QLineEdit::textChanged, check);
  QObject::connect(&count, &QSpinBox::valueChanged, check);
  check();
  QObject::connect(&buttons, &QDialogButtonBox::accepted, &d, &QDialog::accept);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &d, &QDialog::reject);
  form.setContentsMargins(20, 20, 20, 20);
  form.setSpacing(12);
  d.setMinimumWidth(390);
  save->setDefault(true);
  QPropertyAnimation fade(&d, "windowOpacity");
  fade.setDuration(Timing::editorFadeMs);
  fade.setStartValue(0.15);
  fade.setEndValue(1.0);
  fade.start();
  if (!d.exec())
    return false;
  x = {name.text().trimmed(), category.text().trimmed(), count.value(),
       bought.isChecked(), cents()};
  return true;
}
