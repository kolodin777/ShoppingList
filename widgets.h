#ifndef WIDGETS_H
#define WIDGETS_H

#include <QDebug>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QMouseEvent>
#include <QWidget>

// Логирующие обёртки без Q_OBJECT: сигналов/слотов не объявляют.
// Q_OBJECT им не нужен — только виртуальные методы/конструкторы.

class LogLabel : public QLabel
{
public:
    explicit LogLabel(const QString &text, QWidget *parent = nullptr)
        : QLabel(text, parent)
    { qDebug() << "[CREATE] LogLabel" << text; }
    ~LogLabel() override
    { qDebug() << "[DESTROY] LogLabel" << text(); }
};

class LogButton : public QPushButton
{
public:
    explicit LogButton(const QString &text, QWidget *parent = nullptr)
        : QPushButton(text, parent)
    { qDebug() << "[CREATE] LogButton" << text; }
    ~LogButton() override
    { qDebug() << "[DESTROY] LogButton" << text(); }
};

class LogLineEdit : public QLineEdit
{
public:
    explicit LogLineEdit(QWidget *parent = nullptr)
        : QLineEdit(parent)
    { qDebug() << "[CREATE] LogLineEdit"; }
    ~LogLineEdit() override
    { qDebug() << "[DESTROY] LogLineEdit" << text(); }   // + текст в лог
};

// Q_OBJECT обязателен: объявляем сигнал clicked().
class ClickableLabel : public QLabel
{
    Q_OBJECT
public:
    explicit ClickableLabel(const QString &text = "", QWidget *parent = nullptr)
        : QLabel(text, parent)
    { qDebug() << "[CREATE] ClickableLabel" << text; }
    ~ClickableLabel() override
    { qDebug() << "[DESTROY] ClickableLabel" << text(); }

signals:
    void clicked();

protected:
    void mousePressEvent(QMouseEvent *event) override
    {
        qDebug() << "[EVENT] mousePressEvent on ClickableLabel";
        QLabel::mousePressEvent(event);   // сначала базовый — потом сигнал
        emit clicked();
    }
};

#endif // WIDGETS_H