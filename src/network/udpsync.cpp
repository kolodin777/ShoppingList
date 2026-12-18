#include "udpsync.h"
#include "core/constants.h"

std::unique_ptr<QLockFile> registerWindow(const QString &dir, quint16 port,
                                          bool second) {
  if (!port || dir.isEmpty() || !QDir().mkpath(dir))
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
    if (!port || port == own || port > Limits::maxPort)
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

  dialog.setMinimumWidth(440);
  const bool dark = parent->property("darkMode").toBool();
  QFile style(":/styles/share.qss");
  if (style.open(QIODevice::ReadOnly)) {
    dialog.setStyleSheet(
        QString::fromUtf8(style.readAll())
            .arg(dark ? "#182625" : "#ffffff", dark ? "#effaf6" : "#162f2b",
                 dark ? "#afc6c1" : "#566f6a", dark ? "#1d3c36" : "#e7f7f1",
                 dark ? "#82e6c6" : "#08674f", dark ? "#283936" : "#eff3f2",
                 dark ? "#48615b" : "#cddbd7", dark ? "#425f58" : "#718d86"));
  }
  QVBoxLayout layout(&dialog);
  layout.setContentsMargins(26, 24, 26, 22);
  layout.setSpacing(12);
  QLabel title("Кому отправить список?");
  title.setObjectName("title");
  layout.addWidget(&title);
  QFrame identity;
  identity.setObjectName("identity");
  QHBoxLayout info(&identity);
  info.setContentsMargins(15, 8, 7, 8);
  QLabel own(listener.localPort()
                 ? QString("Мой ID   %1").arg(listener.localPort())
                 : "ID недоступен");
  own.setObjectName("own");
  QPushButton copy(QIcon(":/icons/copy.svg"), "Копировать");
  copy.setObjectName("copy");
  copy.setAutoDefault(false);
  copy.setEnabled(listener.localPort() != 0);
  info.addWidget(&own);
  info.addStretch();
  info.addWidget(&copy);
  layout.addWidget(&identity);
  QObject::connect(&copy, &QPushButton::clicked, &dialog, [&] {
    QApplication::clipboard()->setText(QString::number(listener.localPort()));
    copy.setText("Скопировано");
    QTimer::singleShot(Timing::copyFeedbackMs, &copy, [&] { copy.setText("Копировать"); });
  });
  layout.addSpacing(3);
  QFrame tabs;
  tabs.setObjectName("switcher");
  QHBoxLayout choices(&tabs);
  choices.setContentsMargins(4, 4, 4, 4);
  QPushButton byId("По ID"), manual("По IP");
  manual.setObjectName("manual");
  QButtonGroup modes;
  for (auto button : {&byId, &manual}) {
    button->setCheckable(true);
    button->setAutoDefault(false);
    modes.addButton(button);
    choices.addWidget(button, 1);
  }
  byId.setChecked(true);
  layout.addWidget(&tabs);
  QLabel label("ID получателя");
  layout.addWidget(&label);
  QComboBox users;
  users.setEditable(true);
  users.setInsertPolicy(QComboBox::NoInsert);
  users.setObjectName("recipients");
  users.setAccessibleName("ID получателя");
  users.setCompleter(nullptr);
  users.lineEdit()->setPlaceholderText("Выберите или введите ID");
  users.lineEdit()->setValidator(new QRegularExpressionValidator(
      QRegularExpression("[0-9]{0,5}"), &users));
  layout.addWidget(&users);
  QWidget fields;
  QGridLayout form(&fields);
  form.setContentsMargins(0, 0, 0, 0);
  QLineEdit ip, port;
  ip.setObjectName("ip");
  port.setObjectName("port");
  ip.setPlaceholderText("Например, 192.168.1.25");
  port.setPlaceholderText("1–65535");
  port.setValidator(new QIntValidator(1, Limits::maxPort, &port));
  form.addWidget(new QLabel("IP-адрес"), 0, 0);
  form.addWidget(new QLabel("Порт"), 0, 1);
  form.addWidget(&ip, 1, 0);
  form.addWidget(&port, 1, 1);
  form.setColumnStretch(0, 2);
  form.setColumnStretch(1, 1);
  fields.hide();
  layout.addWidget(&fields);
  QLabel hint;
  hint.setMinimumHeight(40);
  hint.setObjectName("hint");
  hint.setWordWrap(true);
  layout.addWidget(&hint);
  QDialogButtonBox buttons(QDialogButtonBox::Cancel);
  buttons.button(QDialogButtonBox::Cancel)->setText("Отмена");
  auto send = buttons.addButton("Отправить", QDialogButtonBox::AcceptRole);
  send->setObjectName("sendList");
  send->setDefault(true);
  send->setIcon(QIcon(":/icons/send.svg"));
  send->setIconSize(QSize(18, 18));
  layout.addSpacing(4);
  layout.addWidget(&buttons);
  QMap<int, QString> known;
  bool chosen = false;
  auto validate = [&] {
    int id = users.currentText().toInt();
    send->setEnabled(false);
    if (bytes.isEmpty() || bytes == "[]")
      hint.setText("Сначала добавьте товары в список.");
    else if (bytes.size() > Limits::maxUdpBytes)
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
        hint.setText("Попросите получателя включить "
                     "приём по сети.");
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
      hint.setText("Получатель найдёт свой ID внизу окна приложения.");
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

  QObject::connect(&manual, &QPushButton::toggled, &dialog, [&](bool on) {
    label.setVisible(!on);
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
  scan.start(Timing::peerScanMs);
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
