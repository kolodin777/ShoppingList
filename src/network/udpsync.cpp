#include "udpsync.h"
bool sendList(QUdpSocket &socket, int port, const QByteArray &bytes) {
  return port && bytes.size() <= 60000 &&
         socket.writeDatagram(bytes, QHostAddress::LocalHost,
                              port == 45471 ? 45472 : 45471) == bytes.size();
}
