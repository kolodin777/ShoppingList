#include "mainwindow.h"
#include "api/rateclient.h"
#include "editor.h"
#include "network/udpsync.h"
#include "storage/dbmanager.h"
#include "widgets/summary.h"
#include <QtConcurrent>
#include <QtNetwork>
int runWindow(QApplication &app) {
  app.setOrganizationName("ShoppingLab");
  app.setApplicationName("ShoppingList");
  bool test = app.arguments().contains("--test");
  QTemporaryDir tmp;
  QString dir = test ? tmp.path()
                     : QStandardPaths::writableLocation(
                           QStandardPaths::AppLocalDataLocation);
  QMainWindow w;
  w.resize(900, 620);
  w.setWindowTitle("Список покупок");
  QUdpSocket socket;
  bool second = app.arguments().contains("--second");
  int port = second ? 45472 : 45471;
  if (second)
    w.setWindowTitle("Второй список покупок");
  if (!test &&
      !socket.bind(QHostAddress::LocalHost, port, QUdpSocket::DontShareAddress))
    socket.bind(QHostAddress::LocalHost, 0, QUdpSocket::DontShareAddress);
  QString base = dir + (second ? "/second" : "/main");
  QString path = base + ".db";
  if (dir.isEmpty() || !QDir().mkpath(dir) || !initialize(path)) {
    if (!test)
      QMessageBox::critical(&w, "SQLite", "Не удалось открыть базу " + path);
    return 1;
  }
  if (!second && !seedFirstList()) {
    if (!test)
      QMessageBox::warning(&w, "Список покупок",
                           "Не удалось загрузить начальный список.");
    else
      return 9;
  }
  if (test) {
    Items initial;
    if (!initial.reload() || initial.rowCount() != 6 || !seedFirstList() ||
        !initial.reload() || initial.rowCount() != 6)
      return 10;
    if (!QSqlQuery().exec("DELETE FROM items") || !seedFirstList() ||
        !initial.reload() || initial.rowCount() != 0)
      return 11;
  }
  auto registration = registerWindow(dir, socket.localPort(), second);
  QSettings settings(base + ".ini", QSettings::IniFormat);
  w.restoreGeometry(settings.value("geometry").toByteArray());
  auto body = new QWidget;
  w.setCentralWidget(body);
  auto layout = new QVBoxLayout(body);
  layout->setContentsMargins(18, 10, 18, 16);
  layout->setSpacing(12);
  auto summary = new Summary;
  layout->addWidget(summary);
  auto row = new QHBoxLayout;
  layout->addLayout(row);
  auto search = new QLineEdit;
  search->setPlaceholderText("Найти товар");
  search->setClearButtonEnabled(true);
  auto category = new QComboBox;
  category->setMinimumContentsLength(12);
  category->setSizeAdjustPolicy(
      QComboBox::AdjustToMinimumContentsLengthWithIcon);
  auto pending = new QCheckBox("Только нужное");
  row->addWidget(search, 2);
  row->addWidget(category, 1);
  row->addWidget(pending);
  Items items;
  Filter filter;
  filter.setSourceModel(&items);
  filter.setSortRole(Qt::EditRole);
  auto table = new QTableView;
  table->setModel(&filter);
  table->hideColumn(0);
  table->setShowGrid(false);
  table->setAlternatingRowColors(true);
  table->verticalHeader()->hide();
  table->verticalHeader()->setDefaultSectionSize(40);
  table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
  table->setSelectionBehavior(QAbstractItemView::SelectRows);
  table->setSelectionMode(QAbstractItemView::SingleSelection);
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->setSortingEnabled(true);
  table->sortByColumn(2, Qt::AscendingOrder);
  layout->addWidget(table);
  auto progress = new QProgressBar;
  layout->addWidget(progress);
  progress->hide();
  auto status = w.statusBar();
  status->addPermanentWidget(new QLabel(
      socket.localPort() ? QString("UDP · %1").arg(socket.localPort())
                         : QString("Приём UDP недоступен")));
  auto clock = new QLabel;
  auto rate = new QLabel;
  status->addPermanentWidget(rate);
  status->addPermanentWidget(clock);
  QTimer timer;
  auto tick = [=] { clock->setText(QTime::currentTime().toString("HH:mm")); };
  QObject::connect(&timer, &QTimer::timeout, tick);
  tick();
  timer.start(1000);
  auto notify = [&](QString s) {
    QFile log(dir + "/log.txt");
    if (log.open(QIODevice::Append))
      log.write(
          (QDateTime::currentDateTime().toString(Qt::ISODate) + " " + s + "\n")
              .toUtf8());
    status->showMessage(s, 5000);
    auto effect = new QGraphicsOpacityEffect;
    summary->setGraphicsEffect(effect);
    auto anim = new QPropertyAnimation(effect, "opacity", effect);
    anim->setDuration(320);
    anim->setStartValue(0.35);
    anim->setEndValue(1.0);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
  };
  auto error = [&](QString s) {
    notify(s);
    QMessageBox::warning(&w, "Список покупок", s);
  };
  auto apply = [&] {
    filter.text = search->text().trimmed();
    filter.group =
        category->currentIndex() > 0 ? category->currentText() : QString();
    filter.pending = pending->isChecked();
    filter.refresh();
  };
  QObject::connect(search, &QLineEdit::textChanged, apply);
  QObject::connect(category, &QComboBox::currentIndexChanged, apply);
  QObject::connect(pending, &QCheckBox::toggled, apply);
  auto reload = [&] {
    if (!items.reload()) {
      error(items.lastError().text());
      return;
    }
    QSet<QString> groups;
    summary->total = items.rowCount();
    summary->done = 0;
    for (int i = 0; i < items.rowCount(); i++) {
      auto x = items.at(i);
      groups.insert(x.category);
      summary->done += x.bought;
    }
    summary->update();
    auto old = filter.group;
    QSignalBlocker block(category);
    category->clear();
    category->addItem("Все категории");
    auto names = groups.values();
    names.sort();
    category->addItems(names);
    category->setCurrentIndex(names.indexOf(old) + 1);
    apply();
  };
  reload();
  auto list = w.menuBar()->addMenu("Список"),
       view = w.menuBar()->addMenu("Вид"),
       data = w.menuBar()->addMenu("Данные"),
       net = w.menuBar()->addMenu("Сеть");
  auto bar = w.addToolBar("Покупки");
  bar->setMovable(false);
  bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
  auto action = [&](QString title, QString key, std::function<void()> fn) {
    auto a = list->addAction(title, &w, fn);
    a->setShortcut(QKeySequence(key));
    bar->addAction(a);
    return a;
  };
  auto selected = [&] {
    auto i = filter.mapToSource(table->currentIndex());
    if (!i.isValid())
      notify("Выберите товар");
    return i.row();
  };
  auto id = [&](int i) { return items.record(i).value(0).toInt(); };
  auto changed = [&](bool ok, QString message) {
    if (!ok) {
      error("Не удалось записать изменения в SQLite");
      return;
    }
    reload();
    notify(message);
  };
  auto edit = [&](bool add) {
    int i = add ? -1 : selected();
    if (!add && i < 0)
      return;
    Item x =
        add ? Item{"",
                   filter.group.isEmpty() ? QString("Продукты") : filter.group,
                   1, false}
            : items.at(i);
    int key = add ? 0 : id(i);
    if (!editItem(&w, x))
      return;
    search->clear();
    category->setCurrentIndex(0);
    pending->setChecked(false);
    changed(writeItem(QSqlDatabase::database(), x, key),
            add ? "Товар добавлен" : "Товар изменён");
  };
  Keys keys;
  keys.edit = [&] { edit(false); };
  keys.remove = [&] {
    int i = selected();
    if (i < 0)
      return;
    int key = id(i);
    if (QMessageBox::question(&w, "Удаление",
                              "Удалить «" + items.at(i).name + "»?",
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::No) == QMessageBox::Yes) {
      QSqlQuery q;
      q.prepare("DELETE FROM items WHERE id=?");
      q.addBindValue(key);
      changed(q.exec() && q.numRowsAffected() == 1, "Товар удалён");
    }
  };
  keys.toggle = [&] {
    int i = selected();
    if (i < 0)
      return;
    auto x = items.at(i);
    x.bought = !x.bought;
    changed(writeItem(QSqlDatabase::database(), x, id(i)), "Статус изменён");
  };
  table->installEventFilter(&keys);
  action("Добавить", "Ctrl+N", [&] {
    edit(true);
  })->setIcon(QIcon(":/add.svg"));
  action("Изменить", "Ctrl+E", keys.edit);
  action("Куплено", "Ctrl+B", keys.toggle);
  action("Удалить", "Ctrl+D", keys.remove);
  QObject::connect(table, &QTableView::doubleClicked, [&](QModelIndex i) {
    if (i.column() != 4)
      keys.edit();
  });
  QObject::connect(table, &QTableView::clicked, [&](QModelIndex i) {
    if (i.column() == 4)
      keys.toggle();
  });
  list->addAction("Сохранить", QKeySequence::Save, &w, [&] {
    settings.sync();
    notify("Изменения автоматически сохранены в SQLite");
  });
  view->addAction("Поиск", QKeySequence::Find, search, [=] {
    search->setFocus();
    search->selectAll();
  });
  view->addAction("По категориям", table,
                  [=] { table->sortByColumn(2, Qt::AscendingOrder); });
  auto dark = view->addAction("Тёмная тема");
  dark->setCheckable(true);
  auto theme = [&](bool d) {
    settings.setValue("dark", d);
    QFile style(":/styles/theme.qss");
    if (!style.open(QIODevice::ReadOnly)) {
      notify("Не удалось загрузить оформление");
      return;
    }
    app.setStyleSheet(QString::fromUtf8(style.readAll())
                          .arg(d ? "#1b2929" : "#edf4f1",
                               d ? "#edf4f1" : "#17332c",
                               d ? "#243737" : "#ffffff"));
  };
  dark->setChecked(settings.value("dark", false).toBool());
  QObject::connect(dark, &QAction::toggled, theme);
  theme(dark->isChecked());
  QFutureWatcher<QString> watcher;
  QObject::connect(&watcher, &QFutureWatcher<QString>::progressValueChanged,
                   progress, &QProgressBar::setValue);
  QObject::connect(&watcher, &QFutureWatcher<QString>::finished, &w, [&] {
    w.setEnabled(true);
    progress->hide();
    if (watcher.result().isEmpty()) {
      reload();
      notify("Покупки импортированы");
    } else
      error(watcher.result());
  });
  auto receive = [&](QString file, QByteArray bytes) {
    if (!w.isEnabled() || QApplication::activeModalWidget())
      return;
    if (QMessageBox::question(
            &w, "Импорт",
            "Добавить товары в список? Повторный импорт создаст дубликаты.") !=
        QMessageBox::Yes)
      return;
    progress->setValue(0);
    progress->show();
    w.setEnabled(false);
    watcher.setFuture(QtConcurrent::run(worker, path, file, bytes));
  };
  data->addAction("Импорт JSON", &w, [&] {
    auto file = QFileDialog::getOpenFileName(
        &w, "Импорт", QCoreApplication::applicationDirPath(), "JSON (*.json)");
    if (!file.isEmpty())
      receive(file, {});
  });
  data->addAction("Экспорт JSON", &w, [&] {
    auto file = QFileDialog::getSaveFileName(&w, "Экспорт", "shopping.json",
                                             "JSON (*.json)");
    if (file.isEmpty())
      return;
    QSaveFile out(file);
    auto bytes = snapshot(items);
    if (!out.open(QIODevice::WriteOnly) || out.write(bytes) != bytes.size() ||
        !out.commit())
      error(out.errorString());
    else
      notify("Экспорт завершён");
  });
  QNetworkAccessManager manager;
  net->addAction("Курс доллара", &w, [&] { requestRate(manager, rate); });
  net->addAction("Открыть второй список", &w, [&] {
    QProcess::startDetached(app.applicationFilePath(), QStringList{"--second"});
  });
  auto transfer = net->addAction("Передать список по UDP", &w, [&] {
    if (sendList(&w, socket, second ? 45471 : 45472, dir, snapshot(items)))
      notify("Пакет отправлен. Проверьте окно получателя.");
  });
  QObject::connect(&socket, &QUdpSocket::readyRead, &w, [&] {
    while (socket.hasPendingDatagrams()) {
      auto packet = socket.receiveDatagram();
      if (packet.senderAddress().isLoopback() &&
          packet.data().size() <= 60000 &&
          QJsonDocument::fromJson(packet.data()).isArray())
        receive({}, packet.data());
    }
  });
  if (test) {
    bool opened = false;
    QTimer::singleShot(0, &w, [&] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!dialog)
        return;
      opened = dialog->findChildren<QSpinBox *>().size() == 2 &&
               dialog->windowTitle() == "Передача списка по UDP";
      dialog->reject();
    });
    transfer->trigger();
    if (!opened)
      return 12;
    Item x{"Молоко", "Напитки", 2, false};
    auto db = QSqlDatabase::database();
    if (!writeItem(db, x) || !items.reload() || items.rowCount() != 1)
      return 2;
    x.bought = true;
    if (!writeItem(db, x, id(0)) || !items.reload() || !items.at(0).bought)
      return 3;
    pending->setChecked(true);
    if (filter.rowCount())
      return 4;
    auto bytes = snapshot(items);
    QUdpSocket receiver, sender;
    if (!receiver.bind(QHostAddress::LocalHost, 0) ||
        !sender.bind(QHostAddress::LocalHost, 0))
      return 8;
    auto peer = registerWindow(dir, receiver.localPort(), true);
    bool detected = false;
    bool conflict = false;
    QTimer::singleShot(0, &w, [&] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!dialog)
        return;
      auto fields = dialog->findChildren<QSpinBox *>();
      auto peers = dialog->findChild<QComboBox *>("udpRecipients");
      detected = peers &&
                 peers->currentData().toInt() == receiver.localPort() &&
                 fields.last()->value() == receiver.localPort();
      auto button = dialog->findChild<QDialogButtonBox *>()->button(
          QDialogButtonBox::Cancel);
      auto submit = dialog->findChild<QDialogButtonBox *>()->buttons();
      submit.removeOne(button);
      QUdpSocket busy;
      busy.bind(QHostAddress::LocalHost, 0, QUdpSocket::DontShareAddress);
      fields.first()->setValue(busy.localPort());
      submit.first()->click();
      conflict = !dialog->findChild<QLabel *>("udpError")->text().isEmpty();
      fields.first()->setValue(sender.localPort());
      submit.first()->click();
      if (dialog->isVisible())
        dialog->reject();
    });
    if (!sendList(&w, sender, receiver.localPort() == 45472 ? 45471 : 45472,
                  dir, bytes) ||
        !detected || !conflict || !receiver.waitForReadyRead(2000) ||
        receiver.receiveDatagram().data() != bytes)
      return 8;
    auto bad = bytes.chopped(1) + ",{}]";
    if (QtConcurrent::run(worker, path, QString(), bad).result().isEmpty() ||
        !items.reload() || items.rowCount() != 1)
      return 5;
    if (!QtConcurrent::run(worker, path, QString(), bytes).result().isEmpty() ||
        !items.reload() || items.rowCount() != 2)
      return 6;
    if (!QSqlQuery().exec("DELETE FROM items") || !items.reload() ||
        items.rowCount())
      return 7;
    w.show();
    app.processEvents();
    return 0;
  }
  notify("Автосохранение включено");
  w.show();
  if (app.arguments().contains("--transfer"))
    QTimer::singleShot(0, transfer, &QAction::trigger);
  int code = app.exec();
  watcher.waitForFinished();
  settings.setValue("geometry", w.saveGeometry());
  return code;
}
