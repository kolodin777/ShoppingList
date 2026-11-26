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
bool sendList(QWidget *parent, QUdpSocket &listener, const QString &dir,
              const QByteArray &bytes) {
  QDialog dialog(parent);
  dialog.setWindowTitle("Поделиться списком");
  dialog.setMinimumWidth(390);
  QVBoxLayout layout(&dialog);
  layout.setContentsMargins(24, 22, 24, 20);
  layout.setSpacing(12);
  QLabel title("Кому отправить список?");
  title.setStyleSheet("font-size:19px;font-weight:600;");
  layout.addWidget(&title);
  QLabel own(listener.localPort()
                 ? QString("Ваш ID · %1").arg(listener.localPort())
                 : "Ваш ID недоступен");
  layout.addWidget(&own);
  QComboBox users;
  users.setEditable(true);
  users.setInsertPolicy(QComboBox::NoInsert);
  users.setObjectName("recipients");
  users.setAccessibleName("ID получателя");
  users.setCompleter(nullptr);
  users.lineEdit()->setPlaceholderText("Выберите или введите ID");
  users.lineEdit()->setValidator(new QRegularExpressionValidator(
      QRegularExpression("[0-9]{0,5}"), &users));
  users.setStyleSheet("QComboBox{padding:4px;} "
                      "QLineEdit{border:none;font-size:17px;padding:4px;}");
  layout.addWidget(&users);

  QCheckBox manual("Указать IP и порт вручную");
  manual.setObjectName("manual");
  QWidget fields;
  QFormLayout form(&fields);
  form.setContentsMargins(0, 0, 0, 0);
  QLineEdit ip, port;
  ip.setObjectName("ip");
  port.setObjectName("port");
  ip.setPlaceholderText("Например, 192.168.1.25");
  port.setPlaceholderText("1–65535");
  port.setValidator(new QIntValidator(1, 65535, &port));
  form.addRow("IPv4 получателя", &ip);
  form.addRow("Порт получателя", &port);
  fields.hide();
  layout.addWidget(&fields);
  layout.addWidget(&manual);
  QLabel hint;
  hint.setWordWrap(true);
  layout.addWidget(&hint);
  QDialogButtonBox buttons(QDialogButtonBox::Cancel);
  buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");
  auto send = buttons.addButton("Отправить", QDialogButtonBox::AcceptRole);
  send->setObjectName("sendList");
  send->setDefault(true);
  send->setStyleSheet(
      "QPushButton{background:#16785f;color:white;border:0;padding:9px 18px;} "
      "QPushButton:hover{background:#119473;} "
      "QPushButton:disabled{background:#859b94;}");
  layout.addSpacing(6);
  layout.addWidget(&buttons);
  QMap<int, QString> known;
  bool chosen = false;
  auto validate = [&] {
    int id = users.currentText().toInt();
    send->setEnabled(false);
    if (bytes.isEmpty() || bytes == "[]")
      hint.setText("Сначала добавьте товары в список.");
    else if (bytes.size() > 60000)
      hint.setText("Список слишком большой. Экспортируйте его в JSON.");
    else if (manual.isChecked()) {
      QHostAddress host(ip.text().trimmed());
      quint16 number = port.text().toUShort();
      if (host.protocol() != QAbstractSocket::IPv4Protocol ||
          host.toString() != ip.text().trimmed() || host.isMulticast() ||
          host == QHostAddress::AnyIPv4 || host == QHostAddress::Broadcast)
        hint.setText("Укажите IPv4-адрес получателя.");
      else if (!number)
        hint.setText("Введите порт от 1 до 65535.");
      else if (host.isLoopback() && number == listener.localPort())
        hint.setText("Это ваш ID. Выберите другой порт.");
      else {
        hint.setText("Для обмена между компьютерами получателю нужно включить "
                     "приём по сети. Доставка не подтверждается.");
        send->setEnabled(true);
      }
    } else if (!listener.localPort())
      hint.setText("Обмен недоступен. Попробуйте открыть приложение заново.");
    else if (id == listener.localPort())
      hint.setText("Это ваш ID. Выберите другого получателя.");
    else if (known.contains(id)) {
      hint.setText(known.value(id) + " · На связи");
      send->setEnabled(true);
    } else if (id)
      hint.setText("Получатель с таким ID сейчас недоступен.");
    else if (known.isEmpty())
      hint.setText(
          "Откройте второй список на этом компьютере. Его ID появится здесь.");
    else
      hint.setText(
          "Выберите ID из списка. Свой ID получатель увидит внизу окна.");
  };
  auto refresh = [&] {
    auto peers = recipients(dir, listener.localPort());
    if (known != peers) {
      QString saved = users.currentText();
      known = peers;
      QSignalBlocker block(&users);
      users.clear();
      for (auto id : known.keys())
        users.addItem(QString::number(id));
      if (!chosen && saved.isEmpty() && known.size() == 1)
        saved = QString::number(known.firstKey());
      users.setCurrentIndex(users.findText(saved));
      users.setEditText(saved);
    }
    validate();
  };
  QObject::connect(users.lineEdit(), &QLineEdit::textEdited, &dialog,
                   [&] { chosen = true; });
  QObject::connect(&users, &QComboBox::activated, &dialog,
                   [&] { chosen = true; });
  QObject::connect(&users, &QComboBox::editTextChanged, &dialog, validate);

  QObject::connect(&manual, &QCheckBox::toggled, &dialog, [&](bool on) {
    users.setVisible(!on);
    fields.setVisible(on);
    if (on)
      ip.setFocus();
    else
      users.setFocus();
    validate();
    dialog.adjustSize();
  });
  QObject::connect(&ip, &QLineEdit::textChanged, &dialog, validate);
  QObject::connect(&port, &QLineEdit::textChanged, &dialog, validate);
  QTimer scan;
  QObject::connect(&scan, &QTimer::timeout, &dialog, refresh);
  refresh();
  scan.start(1000);
  QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog,
                   &QDialog::reject);
  QObject::connect(send, &QPushButton::clicked, &dialog, [&] {
    refresh();
    if (!send->isEnabled())
      return;

    QHostAddress address = manual.isChecked()
                               ? QHostAddress(ip.text().trimmed())
                               : QHostAddress(QHostAddress::LocalHost);
    auto destination = manual.isChecked() ? port.text().toUShort()
                                          : users.currentText().toUShort();
    QUdpSocket outbound;
    auto &sender = address.isLoopback() ? listener : outbound;
    if (sender.writeDatagram(bytes, address, destination) != bytes.size()) {
      scan.stop();
      hint.setText("Не удалось отправить список. Попробуйте ещё раз.");
      return;
    }
    dialog.accept();
  });
  return dialog.exec() == QDialog::Accepted;
}
