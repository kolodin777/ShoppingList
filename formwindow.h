#ifndef FORMWINDOW_H
#define FORMWINDOW_H

#include <QDialog>
#include <QLineEdit>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QComboBox>

class FormWindow : public QDialog
{
    Q_OBJECT
public:
    explicit FormWindow(QWidget *parent = nullptr);
    QString getName() const;
    int getQuantity() const;
    double getPrice() const;
    QString getCategory() const;

private:
    QLineEdit *m_nameEdit;
    QSpinBox *m_qtySpin;
    QDoubleSpinBox *m_priceSpin;
    QComboBox *m_categoryCombo;
};

#endif