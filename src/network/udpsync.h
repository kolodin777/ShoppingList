#pragma once
#include <QtNetwork>
#include <QtWidgets>
std::unique_ptr<QLockFile> registerWindow(const QString &dir, quint16 port,
                                          bool second);
bool sendList(QWidget *parent, QUdpSocket &listener, int target,
              const QString &dir, const QByteArray &bytes);
