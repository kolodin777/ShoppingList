#include "udpsync.h"
bool sendList(QWidget *parent, QUdpSocket &listener, int target,
              const QByteArray &bytes) {
  QDialog dialog(parent);
  dialog.setWindowTitle("Передача списка по UDP");
  dialog.setMinimumWidth(440);
  QFormLayout form(&dialog);
  form.setContentsMargins(22, 20, 22, 20);
  form.setSpacing(12);
  QLineEdit ip("127.0.0.1");
  QSpinBox source, destination;
  for (auto field : {&source, &destination}) {
    field->setRange(1, 65535);
    field->setButtonSymbols(QAbstractSpinBox::NoButtons);
  }
  source.setValue(listener.localPort() ? listener.localPort() : 45471);
  destination.setValue(target);
  form.addRow("IP получателя", &ip);
  form.addRow("Порт отправителя", &source);
  form.addRow("Порт получателя", &destination);
  QLabel hint("Для передачи между окнами оставьте 127.0.0.1. Порт получателя "
              "указан внизу второго окна.");
  hint.setWordWrap(true);
  form.addRow(&hint);
  QLabel message;
  message.setWordWrap(true);
  message.setObjectName("udpError");
  message.hide();
  form.addRow(&message);
  QDialogButtonBox buttons(QDialogButtonBox::Cancel);
  buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");
  auto send = buttons.addButton("Отправить", QDialogButtonBox::AcceptRole);
  send->setDefault(true);
  form.addRow(&buttons);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);
  QObject::connect(send, &QPushButton::clicked, &dialog, [&] {
    auto fail = [&](QString text) {
      message.setText(text);
      message.show();
    };
    QHostAddress address(ip.text().trimmed());
    if (address.protocol() != QAbstractSocket::IPv4Protocol ||
        address.isMulticast() || address == QHostAddress::Broadcast ||
        address == QHostAddress::AnyIPv4)
      return fail("Введите IPv4-адрес получателя.");
    if (bytes == "[]" || bytes.isEmpty())
      return fail("Сначала добавьте хотя бы один товар.");
    if (bytes.size() > 60000)
      return fail("Список больше 60 000 байт. Используйте экспорт JSON.");
    if (address.isLoopback() && (destination.value() == listener.localPort() ||
                                 destination.value() == source.value()))
      return fail("Укажите порт другого окна.");
    QUdpSocket temporary;
    auto socket = &listener;
    if (source.value() != listener.localPort() || !address.isLoopback()) {
      if (!address.isLoopback() && source.value() == listener.localPort())
        return fail("Для внешнего адреса укажите свободный порт отправителя "
                    "вместо локального порта приёма.");
      if (!temporary.bind(address.isLoopback() ? QHostAddress::LocalHost
                                               : QHostAddress::AnyIPv4,
                          source.value(), QUdpSocket::DontShareAddress)) {
        return fail(QString("Не удалось открыть порт %1. Выберите другой порт.")
                        .arg(source.value()));
      }
      socket = &temporary;
    }
    if (socket->writeDatagram(bytes, address, destination.value()) !=
        bytes.size())
      return fail(socket->errorString());
    dialog.accept();
  });
  return dialog.exec() == QDialog::Accepted;
}
