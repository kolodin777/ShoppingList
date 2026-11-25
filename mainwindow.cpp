#include "mainwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>

MainWindow::MainWindow(QWidget *parent) : QWidget(parent)
{
    setWindowTitle("Список покупок");
    resize(800, 600);

    auto *mainLayout = new QVBoxLayout(this);

    // 1. Таблица
    m_model = new ShoppingModel(this);

    // Стартовые товары
    m_model->addItem({"Хлеб", 2, 45.50, "Продукты", false});
    m_model->addItem({"Молоко", 1, 89.00, "Продукты", false});
    m_model->addItem({"Сыр", 1, 450.00, "Продукты", false});
    m_model->addItem({"Мыло", 3, 60.00, "Бытовое", true});
    m_model->addItem({"Наушники", 1, 2500.00, "Техника", false});
    m_model->addItem({"Батарейки", 4, 120.00, "Прочее", false});

    m_tableView = new QTableView(this);
    m_tableView->setModel(m_model);
    m_tableView->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectRows);
    m_tableView->setEditTriggers(QAbstractItemView::NoEditTriggers);
    mainLayout->addWidget(m_tableView);
}

// Пустые заглушки для методов, чтобы не было ошибок линковки (они появятся во втором коммите)
void MainWindow::addItemFromForm() {}
void MainWindow::removeSelected() {}
void MainWindow::updateTotal() {}