#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QTableView>
#include <QPushButton>
#include <QLabel>
#include "shoppingmodel.h"

class MainWindow : public QWidget
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void addItemFromForm();
    void removeSelected();
    void updateTotal();

private:
    QTableView *m_tableView;
    ShoppingModel *m_model;
    QPushButton *m_addBtn;
    QPushButton *m_removeBtn;
    QLabel *m_totalLabel;
};

#endif