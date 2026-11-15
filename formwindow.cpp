#include "formwindow.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDebug>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QIntValidator>
#include <QLabel>
#include <QPushButton>
#include <QResizeEvent>
#include <QSizePolicy>
#include <QVBoxLayout>

FormWindow::FormWindow(QWidget *parent)
    : QWidget(parent)
    , m_name("Имя")
    , m_email("Email")
    , m_age("Возраст")
    , m_country(nullptr)
    , m_description("Описание")
    , m_agree(nullptr)
    , m_rootLayout(nullptr)
    , m_formLayout(nullptr)
    , m_descriptionExpanding(true)
    , m_ageExpanding(false)
{
    setupUi();
    setComfortableMode();
}

FormWindow::~FormWindow() {}

void FormWindow::setupUi()
{
    m_rootLayout = new QVBoxLayout(this);
    auto *title = new QLabel("<b>Анкета</b>", this);
    m_rootLayout->addWidget(title);

    m_formLayout = new QFormLayout();
    m_formLayout->setContentsMargins(0, 0, 0, 0);
    m_formLayout->setSpacing(8);
    m_rootLayout->addLayout(m_formLayout);

    m_name.setHorizontalPolicy(QSizePolicy::Expanding);
    m_name.setVerticalPolicy(QSizePolicy::Fixed);
    m_name.setPlaceholderText("Иван Иванов");
    m_formLayout->addRow("Имя:", &m_name);

    m_email.setHorizontalPolicy(QSizePolicy::Expanding);
    m_email.setVerticalPolicy(QSizePolicy::Fixed);
    m_email.setPlaceholderText("ivan@example.com");
    m_formLayout->addRow("Email:", &m_email);

    m_age.setHorizontalPolicy(QSizePolicy::Fixed);
    m_age.setVerticalPolicy(QSizePolicy::Fixed);
    m_age.setPlaceholderText("лет");
    m_age.setValidator(new QIntValidator(0, 130, &m_age));
    auto *ageRow = new QHBoxLayout();
    ageRow->setContentsMargins(0, 0, 0, 0);
    ageRow->addWidget(&m_age);
    ageRow->addStretch();
    m_formLayout->addRow("Возраст:", ageRow);

    m_country = new QComboBox(this);
    m_country->addItems({"Россия", "Беларусь", "Казахстан", "Другая"});
    m_country->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_formLayout->addRow("Страна:", m_country);

    m_description.setHorizontalPolicy(QSizePolicy::Expanding);
    m_description.setVerticalPolicy(QSizePolicy::Expanding);
    m_description.setPlaceholderText("Расскажите о себе…");
    m_formLayout->addRow("Описание:", &m_description);

    m_agree = new QCheckBox("Я согласен с условиями", this);
    m_agree->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_formLayout->addRow(QString(), m_agree);

    m_trackedFields = { &m_name, &m_email, &m_age, m_country, &m_description, m_agree };

    auto *btnLayout = new QHBoxLayout();
    auto *btnDumpPolicy = new QPushButton("Дамп политик", this);
    auto *btnDumpSizes = new QPushButton("Дамп размеров", this);
    auto *btnCompact = new QPushButton("Компактно", this);
    auto *btnComfort = new QPushButton("Развёрнуто", this);
    auto *btnOk = new QPushButton("OK", this);

    btnLayout->addWidget(btnDumpPolicy);
    btnLayout->addWidget(btnDumpSizes);
    btnLayout->addStretch();
    btnLayout->addWidget(btnCompact);
    btnLayout->addWidget(btnComfort);
    btnLayout->addWidget(btnOk);
    m_rootLayout->addLayout(btnLayout);

    connect(btnCompact, &QPushButton::clicked, this, &FormWindow::setCompactMode);
    connect(btnComfort, &QPushButton::clicked, this, &FormWindow::setComfortableMode);
    connect(btnDumpPolicy, &QPushButton::clicked, this, &FormWindow::dumpSizePolicies);
    connect(btnDumpSizes, &QPushButton::clicked, this, &FormWindow::dumpSizes);
    connect(btnOk, &QPushButton::clicked, this, &FormWindow::onAccept);
}

void FormWindow::resizeEvent(QResizeEvent *event)
{
    QWidget::resizeEvent(event);
    qDebug() << "[WINDOW RESIZE]" << event->size().width() << "x" << event->size().height();
}

void FormWindow::setComfortableMode() {
    m_rootLayout->setContentsMargins(16, 16, 16, 16);
    m_rootLayout->setSpacing(12);
    m_formLayout->setSpacing(10);
}

void FormWindow::setCompactMode() {
    m_rootLayout->setContentsMargins(4, 4, 4, 4);
    m_rootLayout->setSpacing(4);
    m_formLayout->setSpacing(4);
}

void FormWindow::toggleDescriptionPolicy() {
    m_descriptionExpanding = !m_descriptionExpanding;
    m_description.setVerticalPolicy(m_descriptionExpanding ? QSizePolicy::Expanding : QSizePolicy::Fixed);
}

void FormWindow::toggleAgePolicy() {
    m_ageExpanding = !m_ageExpanding;
    m_age.setHorizontalPolicy(m_ageExpanding ? QSizePolicy::Expanding : QSizePolicy::Fixed);
}

void FormWindow::onAccept() { qDebug() << "[OK] Анкета принята"; }
void FormWindow::onReject() { qDebug() << "[CANCEL] Анкета отклонена"; }

void FormWindow::dumpSizes() {
    qDebug() << "===== DUMP SIZES =====";
    for (QWidget *w : m_trackedFields) {
        qDebug() << w->metaObject()->className()
        << "W:" << w->width() << "H:" << w->height()
        << "HintW:" << w->sizeHint().width() << "HintH:" << w->sizeHint().height();
    }
}

void FormWindow::dumpSizePolicies() {
    qDebug() << "===== DUMP POLICIES =====";
    for (QWidget *w : m_trackedFields) {
        qDebug() << w->metaObject()->className()
        << "H:" << policyName(w->sizePolicy().horizontalPolicy())
        << "V:" << policyName(w->sizePolicy().verticalPolicy());
    }
}

QString FormWindow::policyName(QSizePolicy::Policy p) {
    switch (p) {
    case QSizePolicy::Fixed: return "Fixed";
    case QSizePolicy::Minimum: return "Minimum";
    case QSizePolicy::Maximum: return "Maximum";
    case QSizePolicy::Preferred: return "Preferred";
    case QSizePolicy::Expanding: return "Expanding";
    case QSizePolicy::MinimumExpanding: return "MinExpanding";
    case QSizePolicy::Ignored: return "Ignored";
    default: return "Unknown";
    }
}