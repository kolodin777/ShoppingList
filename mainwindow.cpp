#include "mainwindow.h"
#include <QDebug>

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
    setWindowTitle("ЛР2: Дерево объектов Qt");
    resize(520, 600);

    m_rootLayout = new QVBoxLayout(this);

    // Заголовок
    LogLabel *title = new LogLabel("Список покупок: Владелец и потомки", this);
    m_rootLayout->addWidget(title);

    // Статус
    m_status = new LogLabel("Статус: окно создано", this);
    m_status->setWordWrap(true);
    m_rootLayout->addWidget(m_status.data());

    // Панель (Категория)
    m_panel = new LogPanel("Панель-владелец (Продукты)", this);
    m_rootLayout->addWidget(m_panel.data());

    m_panelLayout = new QVBoxLayout(m_panel.data());

    // Товары внутри панели
    LogButton *staticButton = new LogButton("Статический товар (Хлеб)", m_panel.data());
    m_panelLayout->addWidget(staticButton);

    m_movable = new LogButton("Перемещаемый товар (Молоко)", m_panel.data());
    m_panelLayout->addWidget(m_movable.data());

    // Кнопки управления
    m_moveButton = new LogButton("Переместить товар: панель <-> окно", this);
    connect(m_moveButton.data(), &QPushButton::clicked, this, &MainWindow::moveMovableWidget);
    m_rootLayout->addWidget(m_moveButton.data());

    m_deleteButton = new LogButton("Удалить панель (deleteLater)", this);
    connect(m_deleteButton.data(), &QPushButton::clicked, this, &MainWindow::deletePanel);
    m_rootLayout->addWidget(m_deleteButton.data());

    LogButton *detachButton = new LogButton("Демо setParent(nullptr)", this);
    connect(detachButton, &QPushButton::clicked, this, &MainWindow::demoDetaching);
    m_rootLayout->addWidget(detachButton);

    m_rootLayout->addStretch();

    setStatus("Готово. Все виджеты созданы с родителями. Удаление родителя удалит детей.");
}

void MainWindow::setStatus(const QString &text)
{
    if (!m_status.isNull()) {
        m_status->setText(text);
    }
}

void MainWindow::moveMovableWidget()
{
    if (m_movable.isNull()) {
        setStatus("Перемещаемый виджет уже уничтожен.");
        return;
    }
    if (m_panel.isNull()) {
        setStatus("Панель уже удалена. Вернуть виджет в неё невозможно.");
        return;
    }

    if (m_movable->parentWidget() == m_panel.data()) {
        if (!m_panelLayout.isNull()) {
            m_panelLayout->removeWidget(m_movable.data());
        }
        m_movable->setParent(this);
        if (!m_rootLayout.isNull()) {
            m_rootLayout->addWidget(m_movable.data());
        }
        m_movable->setText("Перемещаемый виджет (вне панели)");
        setStatus("setParent(this): главное окно стало новым владельцем.");
    } else {
        if (!m_rootLayout.isNull()) {
            m_rootLayout->removeWidget(m_movable.data());
        }
        m_movable->setParent(m_panel.data());
        if (!m_panelLayout.isNull()) {
            m_panelLayout->addWidget(m_movable.data());
        }
        m_movable->setText("Перемещаемый виджет (в панели)");
        setStatus("Виджет снова стал ребёнком панели.");
    }

    m_movable->show();
    qDebug() << "[SET_PARENT] Новый владелец виджета:" << m_movable->parentWidget()->objectName();
}

void MainWindow::deletePanel()
{
    if (m_panel.isNull()) {
        setStatus("Панель уже удалена.");
        return;
    }

    if (!m_movable.isNull() && m_movable->parentWidget() == m_panel.data()) {
        setStatus("Панель будет удалена. Перемещаемый виджет уничтожится автоматически.");
    } else {
        setStatus("Панель будет удалена. Перемещаемый виджет останется жив.");
    }

    if (!m_deleteButton.isNull()) m_deleteButton->setEnabled(false);
    if (!m_moveButton.isNull()) m_moveButton->setEnabled(false);

    qDebug() << "[DELETE_LATER] Запрошено удаление панели:" << m_panel->objectName();
    m_panel->deleteLater();
}

void MainWindow::demoDetaching()
{
    LogPanel *tempOwner = new LogPanel("TempOwner", this);
    tempOwner->hide();

    new LogLabel("Ребёнок TempOwner", tempOwner);
    LogLabel *detachedChild = new LogLabel("Отвязанный ребёнок", tempOwner);

    qDebug() << "[DEMO] Количество детей tempOwner до detach:" << tempOwner->children().count();

    detachedChild->setParent(nullptr);

    qDebug() << "[DEMO] Количество детей tempOwner после detach:" << tempOwner->children().count();

    setStatus("Демо: один ребёнок отвязан через setParent(nullptr).");

    tempOwner->deleteLater();
    detachedChild->deleteLater();
}