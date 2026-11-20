#pragma once
#include <QtNetwork>
#include <QtWidgets>
bool sendList(QWidget *parent, QUdpSocket &listener, int target,
              const QByteArray &bytes);
