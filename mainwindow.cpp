#include "mainwindow.h"
#include "formwindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>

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

    // 2. Кнопки
    auto *btnLayout = new QHBoxLayout();
    m_addBtn = new QPushButton("Добавить товар (Анкета)");
    m_removeBtn = new QPushButton("Удалить выбранное");
    btnLayout->addWidget(m_addBtn);
    btnLayout->addWidget(m_removeBtn);
    btnLayout->addStretch();
    mainLayout->addLayout(btnLayout);

    // 3. Итог
    m_totalLabel = new QLabel("План: 0.00 руб. | Куплено: 0.00 руб.");
    mainLayout->addWidget(m_totalLabel);

    // Соединения
    connect(m_addBtn, &QPushButton::clicked, this, &MainWindow::addItemFromForm);
    connect(m_removeBtn, &QPushButton::clicked, this, &MainWindow::removeSelected);
    connect(m_model, &ShoppingModel::dataChanged, this, &MainWindow::updateTotal);
    connect(m_model, &ShoppingModel::rowsInserted, this, &MainWindow::updateTotal);
    connect(m_model, &ShoppingModel::rowsRemoved, this, &MainWindow::updateTotal);

    updateTotal();
}

void MainWindow::addItemFromForm()
{
    FormWindow dialog(this);
    if (dialog.exec() == QDialog::Accepted) {
        if (dialog.getName().trimmed().isEmpty()) {
            QMessageBox::warning(this, "Ошибка", "Название не может быть пустым!");
            return;
        }
        ShoppingItem item;
        item.name = dialog.getName();
        item.quantity = dialog.getQuantity();
        item.price = dialog.getPrice();
        item.category = dialog.getCategory();
        item.purchased = false;

        m_model->addItem(item);
    }
}

void MainWindow::removeSelected()
{
    QModelIndexList selected = m_tableView->selectionModel()->selectedRows();
    if (selected.isEmpty()) {
        QMessageBox::information(this, "Внимание", "Выберите строку для удаления.");
        return;
    }
    m_model->removeItem(selected.first().row());
}

void MainWindow::updateTotal()
{
    double plan = m_model->totalCost();
    double fact = m_model->purchasedCost();

    m_totalLabel->setText(QString("План: %1 руб. | Куплено: %2 руб.")
                              .arg(plan, 0, 'f', 2)
                              .arg(fact, 0, 'f', 2));
}