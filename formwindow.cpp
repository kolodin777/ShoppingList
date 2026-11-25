#include "formwindow.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QFormLayout>
#include <QDialogButtonBox>

FormWindow::FormWindow(QWidget *parent) : QDialog(parent)
{
    setWindowTitle("Добавление товара");
    resize(400, 300);

    auto *mainLayout = new QVBoxLayout(this);
    auto *title = new QLabel("<b>Новый товар</b>");
    mainLayout->addWidget(title);

    auto *form = new QFormLayout();
    form->setSpacing(10);

    m_nameEdit = new QLineEdit(this);
    m_nameEdit->setPlaceholderText("Молоко");
    form->addRow("Название:", m_nameEdit);

    m_qtySpin = new QSpinBox(this);
    m_qtySpin->setRange(1, 1000);
    m_qtySpin->setValue(1);
    form->addRow("Количество:", m_qtySpin);

    m_priceSpin = new QDoubleSpinBox(this);
    m_priceSpin->setRange(0, 100000);
    m_priceSpin->setDecimals(2);
    form->addRow("Цена (руб):", m_priceSpin);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItems({"Продукты", "Бытовое", "Техника", "Прочее"});
    form->addRow("Категория:", m_categoryCombo);

    mainLayout->addLayout(form);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    mainLayout->addWidget(buttons);
}

QString FormWindow::getName() const { return m_nameEdit->text(); }
int FormWindow::getQuantity() const { return m_qtySpin->value(); }
double FormWindow::getPrice() const { return m_priceSpin->value(); }
QString FormWindow::getCategory() const { return m_categoryCombo->currentText(); }