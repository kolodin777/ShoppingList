#include "mainwindow.h"
#include "widgets.h"
#include "formwindow.h"
#include <QDebug>
#include <QGroupBox>
#include <QScrollArea>
#include <QLabel>
#include <QLineEdit>
#include <QComboBox>
#include <QCheckBox>
#include <QIntValidator>
#include <QFont>
#include <QMap>

MainWindow::MainWindow(QWidget *parent)
    : QWidget(parent)
{
    setupUi();
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setObjectName("MainWindow");
    setWindowTitle("Список покупок");
    resize(700, 750);

    auto *mainVBox = new QVBoxLayout(this);
    mainVBox->setContentsMargins(0, 0, 0, 0);

    m_tabs = new QTabWidget(this);
    mainVBox->addWidget(m_tabs);

    auto *shoppingTab = new QWidget();
    auto *shoppingLayout = new QVBoxLayout(shoppingTab);

    m_rootLayout = new QVBoxLayout();

    auto *inputRow = new QHBoxLayout();
    m_nameEdit = new LogLineEdit(this);
    m_nameEdit->setPlaceholderText("Название товара");
    inputRow->addWidget(m_nameEdit.data(), 3);

    m_qtyEdit = new LogLineEdit(this);
    m_qtyEdit->setPlaceholderText("Кол-во");
    m_qtyEdit->setValidator(new QIntValidator(1, 999, m_qtyEdit.data()));
    inputRow->addWidget(m_qtyEdit.data(), 1);

    m_categoryCombo = new QComboBox(this);
    m_categoryCombo->addItems({"Продукты", "Бытовое", "Техника", "Прочее"});
    inputRow->addWidget(m_categoryCombo.data(), 2);

    m_addButton = new LogButton("Добавить", this);
    inputRow->addWidget(m_addButton.data());
    m_rootLayout->addLayout(inputRow);

    auto *crudRow = new QHBoxLayout();
    m_deleteButton = new LogButton("Удалить выбранное", this);
    crudRow->addWidget(m_deleteButton.data());
    m_toggleButton = new LogButton("Куплено / Не куплено", this);
    crudRow->addWidget(m_toggleButton.data());
    m_rootLayout->addLayout(crudRow);

    auto *scroll = new QScrollArea(this);
    scroll->setWidgetResizable(true);
    auto *groupContainer = new QWidget(scroll);
    m_groupLayout = new QVBoxLayout(groupContainer);
    m_groupLayout->setAlignment(Qt::AlignTop);
    scroll->setWidget(groupContainer);
    m_rootLayout->addWidget(scroll, 1);

    auto *timerRow = new QHBoxLayout();
    m_blinkStartButton = new LogButton("Запустить мигание", this);
    timerRow->addWidget(m_blinkStartButton.data());
    m_blinkStopButton = new LogButton("Остановить мигание", this);
    timerRow->addWidget(m_blinkStopButton.data());
    m_switchHandlerButton = new LogButton("Переподключить таймер", this);
    timerRow->addWidget(m_switchHandlerButton.data());
    m_rootLayout->addLayout(timerRow);

    m_clickLabel = new ClickableLabel("Кликните сюда (mousePressEvent)", this);
    m_clickLabel->setAlignment(Qt::AlignCenter);
    m_clickLabel->setStyleSheet("border: 1px dashed #888; padding: 8px;");
    m_rootLayout->addWidget(m_clickLabel.data());

    m_status = new QLabel("Готово. Добавьте товар.", this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status.data());

    shoppingLayout->addLayout(m_rootLayout);

    auto *formTab = new FormWindow(this);

    m_tabs->addTab(shoppingTab, "Список покупок");
    m_tabs->addTab(formTab, "Анкета");

    m_blinkTimer = new QTimer(this);
    m_blinkTimer->setInterval(500);
    m_timerConn = connect(m_blinkTimer, &QTimer::timeout, this, &MainWindow::onTimerTimeout);

    connect(m_addButton.data(), &QPushButton::clicked, this, &MainWindow::addItem);
    connect(m_deleteButton.data(), &QPushButton::clicked, this, &MainWindow::removeSelectedItem);
    connect(m_toggleButton.data(), &QPushButton::clicked, this, &MainWindow::togglePurchased);
    connect(m_blinkStartButton.data(), &QPushButton::clicked, this, &MainWindow::startTimerBlink);
    connect(m_blinkStopButton.data(), &QPushButton::clicked, this, &MainWindow::stopTimerBlink);
    connect(m_switchHandlerButton.data(), &QPushButton::clicked, this, &MainWindow::switchHandlerMode);

    connect(m_clickLabel.data(), &ClickableLabel::clicked, this, [this]() {
        qDebug() << "[LAMBDA] clicked() от ClickableLabel";
        setStatus("Метка нажата: mousePressEvent → clicked() → лямбда-слот.");
    });
}

void MainWindow::setStatus(const QString &text)
{
    if (!m_status.isNull())
        m_status->setText(text);
}

void MainWindow::addItem()
{
    const QString name = m_nameEdit->text().trimmed();
    const int qty = m_qtyEdit->text().toInt();

    if (name.isEmpty() || qty <= 0) {
        setStatus("Ошибка: введите название и положительное количество.");
        return;
    }

    m_items.append({name, qty, m_categoryCombo->currentText(), false});
    qDebug() << "[CREATE] Товар:" << name << "кол-во:" << qty;

    m_nameEdit->clear();
    m_qtyEdit->clear();
    rebuildGroupedView();
    setStatus(QString("Добавлено: %1 × %2").arg(name).arg(qty));
}

void MainWindow::removeSelectedItem()
{
    if (m_groupLayout.isNull()) return;

    for (QCheckBox *cb : m_groupLayout->findChildren<QCheckBox*>()) {
        if (!cb->isChecked()) continue;

        const int idx = cb->property("itemIndex").toInt();
        if (idx >= 0 && idx < m_items.size()) {
            qDebug() << "[DELETE] Товар:" << m_items[idx].name;
            m_items.removeAt(idx);
            rebuildGroupedView();
            setStatus("Товар удалён.");
            return;
        }
    }
    setStatus("Не выбран товар для удаления (отметьте чекбокс).");
}

void MainWindow::togglePurchased()
{
    if (m_groupLayout.isNull()) return;

    for (QCheckBox *cb : m_groupLayout->findChildren<QCheckBox*>()) {
        if (!cb->isChecked()) continue;

        const int idx = cb->property("itemIndex").toInt();
        if (idx >= 0 && idx < m_items.size()) {
            m_items[idx].purchased = !m_items[idx].purchased;
            qDebug() << "[UPDATE] Товар:" << m_items[idx].name
                     << "куплено:" << m_items[idx].purchased;
            rebuildGroupedView();
            setStatus(m_items[idx].purchased ? "Отмечено как куплено."
                                             : "Снята отметка.");
            return;
        }
    }
    setStatus("Не выбран товар для отметки (отметьте чекбокс).");
}

void MainWindow::rebuildGroupedView()
{
    if (m_groupLayout.isNull()) return;

    QLayoutItem *child;
    while ((child = m_groupLayout->takeAt(0)) != nullptr) {
        if (child->widget())
            child->widget()->deleteLater();
        delete child;
    }

    QMap<QString, QList<int>> groups;
    for (int i = 0; i < m_items.size(); ++i)
        groups[m_items[i].category].append(i);

    for (auto it = groups.constBegin(); it != groups.constEnd(); ++it) {
        auto *box = new QGroupBox(it.key(), this);
        auto *v = new QVBoxLayout(box);

        for (int idx : it.value()) {
            const ShoppingItem &item = m_items[idx];
            auto *row = new QCheckBox(
                QString("%1 × %2%3")
                    .arg(item.name)
                    .arg(item.quantity)
                    .arg(item.purchased ? "  ✔ куплено" : ""),
                box);
            row->setProperty("itemIndex", idx);

            connect(row, &QCheckBox::toggled, this, [idx](bool checked) {
                if (checked)
                    qDebug() << "[CONNECT] Выбран товар idx =" << idx;
            });

            if (item.purchased) {
                QFont f = row->font();
                f.setStrikeOut(true);
                row->setFont(f);
            }
            v->addWidget(row);
        }
        m_groupLayout->addWidget(box);
    }
}

void MainWindow::startTimerBlink()
{
    if (m_blinkTimer->isActive()) return;
    m_blinkTimer->start();
    setStatus("QTimer запущен.");
    qDebug() << "[TIMER] start()";
}

void MainWindow::stopTimerBlink()
{
    if (!m_blinkTimer->isActive()) return;
    m_blinkTimer->stop();
    setStatus("QTimer остановлен.");
    qDebug() << "[TIMER] stop()";
}

void MainWindow::onTimerTimeout()
{
    m_blinkOn = !m_blinkOn;
    if (m_status) {
        m_status->setStyleSheet(m_blinkOn
                                    ? "background-color: #d32f2f; color: white; font-weight: bold; padding: 6px; border-radius: 4px;"
                                    : "background-color: #c8e6c9; color: black; padding: 6px; border-radius: 4px;");
    }
    qDebug() << "[TIMEOUT] on =" << m_blinkOn;
}

void MainWindow::switchHandlerMode()
{
    disconnect(m_timerConn);
    qDebug() << "[DISCONNECT] Старое соединение разорвано";

    if (m_timerHandlerModeA) {
        m_modeACounter = 0;
        m_timerConn = connect(m_blinkTimer, &QTimer::timeout, this, [this]() {
            ++m_modeACounter;
            qDebug() << "[LAMBDA-A] timeout(), счётчик =" << m_modeACounter;
            if (m_status)
                m_status->setText(QString("Режим A: timeout #%1").arg(m_modeACounter));
        });
        setStatus("Обработчик: Режим A.");
    } else {
        m_modeBCounter = 0;
        m_timerConn = connect(m_blinkTimer, &QTimer::timeout, this, [this]() {
            ++m_modeBCounter;
            qDebug() << "[LAMBDA-B] timeout(), счётчик =" << m_modeBCounter;
            if (m_status)
                m_status->setText(QString("Режим B: timeout #%1").arg(m_modeBCounter));
        });
        setStatus("Обработчик: Режим B.");
    }
    m_timerHandlerModeA = !m_timerHandlerModeA;
    qDebug() << "[CONNECT] Новое соединение установлено";
}