#pragma once
#include <QtNetwork>
bool sendList(QUdpSocket &socket, int port, const QByteArray &bytes);
