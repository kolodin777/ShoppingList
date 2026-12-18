#pragma once
#include "models/items.h"
#include <QPromise>
bool initialize(QString path);
bool writeItem(QSqlDatabase db, const Item &x, int id = 0);
QByteArray snapshot(const Items &items);
QString importData(QPromise<QString> &progress, QString path, QString file,
                   QByteArray bytes);
void worker(QPromise<QString> &p, QString path, QString file, QByteArray bytes);

bool seedFirstList();

QString mergeDuplicates(QSqlDatabase db);
QString saveAndMerge(QSqlDatabase db, const Item &item, int id = 0);
