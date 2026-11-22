#include "udpsync.h"

std::unique_ptr<QLockFile> registerWindow(const QString &dir, quint16 port,
                                          bool second) {
  if (!port)
    return {};
  auto lock = std::make_unique<QLockFile>(QDir(dir).filePath(
      QString("udp-%1-%2.lock").arg(second ? "second" : "main").arg(port)));
  lock->setStaleLockTime(0);
  if (!lock->tryLock())
    return {};
  return lock;
}
static QMap<int, QString> recipients(const QString &dir, int own) {
  QMap<int, QString> result;
  QDir folder(dir);
  for (auto file : folder.entryList({"udp-*.lock"}, QDir::Files)) {
    auto match =
        QRegularExpression("^udp-(main|second)-([0-9]+)[.]lock$").match(file);
    int port = match.captured(2).toInt();
    if (!port || port == own || port > 65535)
      continue;
    QLockFile probe(folder.filePath(file));
    probe.setStaleLockTime(0);
    if (probe.tryLock() || probe.error() != QLockFile::LockFailedError)
      continue;
    result.insert(port, match.captured(1) == "second" ? "Второй список"
                                                      : "Основной список");
  }
  return result;
}
bool sendList(QWidget *parent, QUdpSocket &listener, int target,
              const QString &dir, const QByteArray &bytes) {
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

  QComboBox windows;
  windows.setObjectName("udpRecipients");
  QLabel hint;
  hint.setWordWrap(true);
  form.addRow("Открытые окна", &windows);
  form.addRow(&hint);
  bool manual = false;
  QMap<int, QString> known;
  auto refresh = [&] {
    bool local = ip.text().trimmed() == "127.0.0.1";
    auto peers =
        local ? recipients(dir, listener.localPort()) : QMap<int, QString>{};
    if (peers != known || windows.count() == 0) {
      known = peers;
      windows.clear();
      windows.addItem("Указать порт вручную", 0);
      for (auto i = peers.cbegin(); i != peers.cend(); ++i)
        windows.addItem(QString("%1 · %2").arg(i.value()).arg(i.key()),
                        i.key());
      if (!manual && peers.size() == 1)
        destination.setValue(peers.firstKey());
    }
    windows.setEnabled(!peers.isEmpty());
    windows.setCurrentIndex(qMax(0, windows.findData(destination.value())));
    if (!local)
      hint.setText("Автопоиск работает только для 127.0.0.1.");
    else if (peers.isEmpty())
      hint.setText("Других окон не найдено. Откройте «Сеть → Открыть второй "
                   "список» или введите порт вручную.");
    else if (peers.contains(destination.value()))
      hint.setText(QString("Получатель — %1, порт %2")
                       .arg(peers.value(destination.value()))
                       .arg(destination.value()));
    else
      hint.setText("Выберите окно получателя или укажите его порт вручную.");
  };
  QObject::connect(&windows, &QComboBox::activated, &dialog, [&](int index) {
    manual = true;
    if (index > 0) {
      destination.setValue(windows.itemData(index).toInt());
      refresh();
    } else {
      destination.setFocus();
      destination.selectAll();
    }
  });
  QObject::connect(&destination, &QSpinBox::valueChanged, &dialog, [&] {
    if (destination.hasFocus())
      manual = true;
  });
  QObject::connect(&ip, &QLineEdit::textChanged, &dialog, refresh);
  QTimer scan;
  QObject::connect(&scan, &QTimer::timeout, &dialog, refresh);
  refresh();
  scan.start(1000);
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
