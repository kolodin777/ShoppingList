#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QWidget>
#include <QPointer>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QMap>
#include <QList>
#include <QTimer>
#include <QMetaObject>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QTabWidget>
#include "widgets.h"
#include "formwindow.h"

class MainWindow : public QWidget
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void addItem();
    void removeSelectedItem();
    void togglePurchased();
    void startTimerBlink();
    void stopTimerBlink();
    void onTimerTimeout();
    void switchHandlerMode();

private:
    struct ShoppingItem {
        QString name;
        int     quantity = 0;
        QString category;
        bool    purchased = false;
    };

    void setupUi();
    void setStatus(const QString &text);
    void rebuildGroupedView();

    QList<ShoppingItem> m_items;

    QTimer *m_blinkTimer = nullptr;
    QMetaObject::Connection m_timerConn;
    bool m_timerHandlerModeA = true;
    bool m_blinkOn           = false;
    int  m_modeACounter      = 0;
    int  m_modeBCounter      = 0;

    QPointer<QTabWidget>   m_tabs;
    QPointer<QVBoxLayout>  m_rootLayout;
    QPointer<QVBoxLayout>  m_groupLayout;
    QPointer<LogLineEdit>  m_nameEdit;
    QPointer<LogLineEdit>  m_qtyEdit;
    QPointer<QComboBox>    m_categoryCombo;
    QPointer<LogButton>    m_addButton;
    QPointer<LogButton>    m_deleteButton;
    QPointer<LogButton>    m_toggleButton;
    QPointer<LogButton>    m_blinkStartButton;
    QPointer<LogButton>    m_blinkStopButton;
    QPointer<LogButton>    m_switchHandlerButton;
    QPointer<ClickableLabel> m_clickLabel;
    QPointer<QLabel>       m_status;
};

#endif // MAINWINDOW_H