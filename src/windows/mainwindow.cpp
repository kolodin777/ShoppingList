#include "mainwindow.h"
#include "core/constants.h"
#include "api/rateclient.h"
#include "editor.h"
#include "network/udpsync.h"
#include "storage/dbmanager.h"
#include "widgets/summary.h"
#include <QtConcurrent>
#include <QtNetwork>
int runWindow(QApplication &app, const QString &dataRoot) {
  app.setOrganizationName("ShoppingLab");
  app.setApplicationName("ShoppingList");
  bool test = app.arguments().contains("--test");
  const bool demo = app.arguments().contains("--demo");
  QTemporaryDir tmp;
  const QString root = dataRoot.isEmpty()
                           ? QStandardPaths::writableLocation(
                                 QStandardPaths::AppLocalDataLocation)
                           : dataRoot;
  const QString dir = (test || demo) ? tmp.path() : root;
  // Share only the discovery files, never the temporary shopping databases.
  const QString registry =
      demo && !test ? QDir(root).filePath("demo-peers") : dir;
  QMainWindow w;
  w.resize(990, 720);
  w.setWindowTitle("Список покупок");
  QUdpSocket socket;
  bool second = app.arguments().contains("--second");
  if (second)
    w.setWindowTitle("Второй список покупок");
  if (demo)
    w.setWindowTitle(w.windowTitle() + " — Демо");
  if (!test)
    socket.bind(QHostAddress::LocalHost, 0, QUdpSocket::DontShareAddress);
  QString base = dir + (second ? "/second" : "/main");
  QString path = base + ".db";
  if (test && app.arguments().contains("--migration")) {
    {
      auto legacy = QSqlDatabase::addDatabase("QSQLITE", "legacy");
      legacy.setDatabaseName(path);
      if (!legacy.open())
        return 17;
      QSqlQuery q(legacy);
      if (!q.exec(
              "CREATE TABLE items(id INTEGER PRIMARY KEY AUTOINCREMENT,name "
              "TEXT,category TEXT,quantity INTEGER,bought INTEGER)") ||
          !q.exec("INSERT INTO items VALUES(27,'Молоко','Тест',3,1)"))
        return 18;
    }
    QSqlDatabase::removeDatabase("legacy");
    if (!initialize(path))
      return 19;
    Items migrated;
    if (!migrated.reload() || migrated.rowCount() != 1 ||
        !migrated.at(0).bought || migrated.at(0).amount() != 26970 ||
        migrated.record(0).value(0).toInt() != 27)
      return 20;
    return QSqlQuery().exec("UPDATE items SET price=NULL") ? 21 : 0;
  }
  if (dir.isEmpty() || !QDir().mkpath(dir) || !initialize(path)) {
    if (!test)
      QMessageBox::critical(&w, "SQLite", "Не удалось открыть базу " + path);
    return 1;
  }
  if (!test && !demo) {
    auto db = QSqlDatabase::database();
    if (!db.transaction() || !mergeDuplicates(db).isEmpty() || !db.commit()) {
      db.rollback();
      QMessageBox::warning(
          &w, "Список покупок",
          "Не удалось объединить повторы. Исходный список сохранён.");
    }
  }
  if (demo && !test && !second) {
    if (!QSqlQuery().exec(
            "INSERT INTO items(name,category,quantity,bought,price) "
            "VALUES('Молоко','Молочные "
            "продукты',2,1,8990),('Хлеб','Выпечка',1,0,5490),('Яблоки','Фрукты'"
            ",3,0,14990),('Бананы','Фрукты',1,1,12990)"))
      return 25;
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
  auto registration = registerWindow(registry, socket.localPort(), second);
  QSettings settings(base + ".ini", QSettings::IniFormat);
  w.restoreGeometry(settings.value("geometry").toByteArray());
  auto body = new QWidget;
  w.setCentralWidget(body);
  auto layout = new QVBoxLayout(body);
  layout->setContentsMargins(18, 10, 18, 16);
  layout->setSpacing(12);
  auto summary = new Summary;
  auto top = new QHBoxLayout;
  layout->addLayout(top);
  top->addWidget(summary, 1);
  auto currency = new QFrame;
  currency->setObjectName("currency");
  auto tabs = new QHBoxLayout(currency);
  tabs->setContentsMargins(4, 4, 4, 4);
  tabs->setSpacing(2);
  auto rub = new QPushButton("₽  RUB"), usd = new QPushButton("$  USD");
  auto modes = new QButtonGroup(&w);
  for (auto button : {rub, usd}) {
    button->setCheckable(true);
    button->setCursor(Qt::PointingHandCursor);
    modes->addButton(button);
    tabs->addWidget(button);
  }
  rub->setChecked(true);
  usd->setToolTip("Пересчитать стоимость в доллары США");
  top->addWidget(currency, 0, Qt::AlignVCenter);
  auto row = new QHBoxLayout;
  layout->addLayout(row);
  auto search = new QLineEdit;
  search->setPlaceholderText("Найти товар");
  search->setClearButtonEnabled(true);
  auto category = new QComboBox;
  category->setMinimumContentsLength(12);
  category->setSizeAdjustPolicy(
      QComboBox::AdjustToMinimumContentsLengthWithIcon);
  auto pending = new QCheckBox("Скрыть купленные");
  row->addWidget(search, 2);
  row->addWidget(category, 1);
  row->addWidget(pending);
  Items items;
  Filter filter;
  filter.setSourceModel(&items);
  filter.setSortRole(Qt::EditRole);
  auto table = new QTableView;
  table->setModel(&filter);
  table->hideColumn(Items::Id);
  table->setShowGrid(false);
  table->setAlternatingRowColors(true);
  table->verticalHeader()->hide();
  table->verticalHeader()->setDefaultSectionSize(40);
  table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

  auto header = table->horizontalHeader();
  header->moveSection(Items::Bought, Items::Amount);
  for (int col : {Items::Quantity, Items::Bought, Items::Price, Items::Amount}) {
    header->setSectionResizeMode(col, QHeaderView::Interactive);
    header->resizeSection(col, col == Items::Quantity   ? 90
                               : col == Items::Bought ? 110
                               : col == Items::Price ? 122
                                          : 140);
  }
  header->setMinimumSectionSize(80);
  table->setStyleSheet("QTableView::item{padding:0 10px;}");
  table->setSelectionBehavior(QAbstractItemView::SelectRows);
  table->setSelectionMode(QAbstractItemView::SingleSelection);
  table->setEditTriggers(QAbstractItemView::NoEditTriggers);
  table->setSortingEnabled(true);
  table->sortByColumn(Items::Category, Qt::AscendingOrder);
  layout->addWidget(table);

  auto budget = new Budget;
  layout->addWidget(budget);
  auto progress = new QProgressBar;
  layout->addWidget(progress);
  progress->hide();
  auto status = w.statusBar();
  status->addPermanentWidget(new QLabel(
      socket.localPort() ? QString("Мой ID · %1").arg(socket.localPort())
                         : QString("ID недоступен")));
  auto clock = new QLabel;
  auto rate = new QLabel;
  status->addPermanentWidget(rate);
  status->addPermanentWidget(clock);
  QTimer timer;
  auto tick = [=] { clock->setText(QTime::currentTime().toString("HH:mm")); };
  QObject::connect(&timer, &QTimer::timeout, tick);
  tick();
  timer.start(Timing::clockTickMs);
  auto notify = [&](QString s) {
    QFile log(dir + "/log.txt");
    if (log.open(QIODevice::Append))
      log.write(
          (QDateTime::currentDateTime().toString(Qt::ISODate) + " " + s + "\n")
              .toUtf8());
    status->showMessage(s, Timing::notificationMs);
    auto effect = new QGraphicsOpacityEffect;
    summary->setGraphicsEffect(effect);
    auto anim = new QPropertyAnimation(effect, "opacity", effect);
    anim->setDuration(Timing::progressFadeMs);
    anim->setStartValue(0.35);
    anim->setEndValue(1.0);
    anim->start(QAbstractAnimation::DeleteWhenStopped);
  };
  auto error = [&](QString s) {
    notify(s);
    QMessageBox::warning(&w, "Список покупок", s);
  };
  struct Totals {
    int count = 0, bought = 0;
    qint64 total = 0, paid = 0;
    void add(const Item &item, double rate) {
      auto amount = item.amount(rate);
      ++count;
      total += amount;
      if (item.bought) {
        ++bought;
        paid += amount;
      }
    }
  };
  Totals all;
  QMap<QString, Totals> groups;
  auto apply = [&] {
    filter.m_text = search->text().trimmed();
    filter.m_group =
        category->currentIndex() > 0 ? category->currentText() : QString();
    filter.m_pending = pending->isChecked();
    filter.refresh();
    const auto selectedTotals = filter.m_group.isEmpty() ? all : groups.value(filter.m_group);
    summary->m_category = budget->m_category = filter.m_group;
    summary->m_total = selectedTotals.count;
    summary->m_done = selectedTotals.bought;
    budget->m_total = selectedTotals.total;
    budget->m_paid = selectedTotals.paid;
    budget->m_listTotal = all.total;
    budget->setMinimumHeight(filter.m_group.isEmpty() ? 94 : 110);
    summary->update();
    budget->update();
  };
  QObject::connect(search, &QLineEdit::textChanged, apply);
  QObject::connect(category, &QComboBox::currentIndexChanged, apply);
  QObject::connect(pending, &QCheckBox::toggled, apply);
  auto reload = [&] {
    if (!items.reload()) {
      error(items.lastError().text());
      return;
    }
    all = {};
    groups.clear();
    for (int i = 0; i < items.rowCount(); ++i) {
      const auto item = items.at(i);
      all.add(item, items.m_rate);
      groups[item.category].add(item, items.m_rate);
    }
    auto old = filter.m_group;
    QSignalBlocker block(category);
    category->clear();
    category->addItem("Все категории");
    const auto names = groups.keys();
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
  auto id = [&](int i) { return items.record(i).value(Items::Id).toInt(); };
  auto changed = [&](bool ok, QString message) {
    if (!ok) {
      error("Не удалось записать изменения в SQLite");
      return;
    }
    reload();
    notify(message);
  };
  auto save = [&](const Item &item, int key, const QString &message) {
    auto issue = saveAndMerge(QSqlDatabase::database(), item, key);
    if (!issue.isEmpty()) {
      error(issue);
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
                   filter.m_group.isEmpty() ? QString("Продукты") : filter.m_group,
                   1, false}
            : items.at(i);
    int key = add ? 0 : id(i);
    if (!editItem(&w, x))
      return;
    search->clear();
    if (x.category != filter.m_group)
      category->setCurrentIndex(0);
    pending->setChecked(false);
    save(x, key, add ? "Товар добавлен" : "Товар изменён");
  };
  Keys keys;
  keys.m_edit = [&] { edit(false); };
  keys.m_remove = [&] {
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
  keys.m_toggle = [&] {
    int i = selected();
    if (i < 0)
      return;
    auto x = items.at(i);
    x.bought = !x.bought;
    save(x, id(i), "Статус изменён");
  };
  table->installEventFilter(&keys);
  action("Добавить", "Ctrl+N", [&] {
    edit(true);
  })->setIcon(QIcon(":/add.svg"));
  action("Изменить", "Ctrl+E", keys.m_edit);
  action("Куплено", "Ctrl+B", keys.m_toggle);
  action("Удалить", "Ctrl+D", keys.m_remove);
  QObject::connect(table, &QTableView::doubleClicked, [&](QModelIndex i) {
    if (i.column() != Items::Bought)
      keys.m_edit();
  });
  QObject::connect(table, &QTableView::clicked, [&](QModelIndex i) {
    if (i.column() == Items::Bought)
      keys.m_toggle();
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
                  [=] { table->sortByColumn(Items::Category, Qt::AscendingOrder); });
  auto switchTheme = view->addAction(QString());
  auto theme = [&](bool d) {
    QFile style(":/styles/theme.qss");
    if (!style.open(QIODevice::ReadOnly)) {
      notify("Не удалось загрузить оформление");
      return;
    }
    w.setProperty("darkMode", d);
    settings.setValue("dark", d);
    switchTheme->setText(d ? "Светлая тема" : "Тёмная тема");
    app.setStyleSheet(QString::fromUtf8(style.readAll())
                          .arg(d ? "#1b2929" : "#edf4f1",
                               d ? "#edf4f1" : "#17332c",
                               d ? "#243737" : "#ffffff"));
  };
  theme(settings.value("dark", false).toBool());
  QObject::connect(switchTheme, &QAction::triggered, &w, [&] {
    theme(!w.property("darkMode").toBool());
  });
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
  auto receive = [&](QString file, QByteArray bytes, QString from = {}) {
    if (!w.isEnabled() || QApplication::activeModalWidget())
      return;
    if (QMessageBox::question(
            &w, !from.isEmpty() ? "Вам отправили список" : "Импорт",
            (from.isEmpty() ? QString() : QString("Список от %1. ").arg(from)) +
                "Добавить товары? У одинаковых позиций количество сложится.") !=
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

  double saved = settings.value("usdRate").toDouble();
  QDate date = settings.value("usdDate").toDate();
  bool manual = settings.value("manualRate").toBool();
  if (!date.isValid() || !(saved >= Limits::minRate && saved <= Limits::maxRate))
    saved = 0;
  bool waiting = false;
  auto display = [&](bool dollars) {
    dollars = dollars && saved > 0;
    (dollars ? usd : rub)->setChecked(true);
    items.m_rate = dollars ? saved : 0;
    budget->m_dollars = dollars;
    w.setProperty("displayRate", items.m_rate);
    settings.setValue("dollars", dollars);
    rate->setText(dollars ? QString("1 $ = %1 ₽ · %2%3")
                                .arg(saved, 0, 'f', 4)
                                .arg(date.toString("dd.MM.yyyy"))
                                .arg(manual ? " · вручную" : "")
                          : QString());
    reload();
  };
  auto saveRate = [&](double value, QDate day, bool entered) {
    saved = value;
    date = day;
    manual = entered;
    settings.setValue("usdRate", value);
    settings.setValue("usdDate", day);
    settings.setValue("manualRate", entered);
    display(true);
  };
  auto updateRate = net->addAction("Обновить курс доллара");
  auto enterRate = net->addAction("Указать курс вручную…");
  auto inputRate = [&] {
    bool ok = false;
    auto value = QInputDialog::getDouble(&w, "Курс доллара",
                                         "Сколько рублей за 1 доллар США?",
                                         saved, Limits::minRate, Limits::maxRate, 4, &ok);
    if (ok)
      saveRate(value, QDate::currentDate(), true);
  };
  auto fetch = [&] {
    if (waiting)
      return;
    waiting = true;
    updateRate->setEnabled(false);
    enterRate->setEnabled(false);
    rate->setText("Загрузка курса…");
    requestRate(manager, [&](double value, QDate day) {
      waiting = false;
      updateRate->setEnabled(true);
      enterRate->setEnabled(true);
      if (value > 0) {
        if (usd->isChecked())
          saveRate(value, day, false);
        else
          rate->clear();
      } else if (usd->isChecked()) {
        display(saved > 0);
        if (saved > 0)
          status->showMessage("Используется сохранённый курс", Timing::savedRateNoticeMs);
        else if (QMessageBox::question(
                     &w, "Курс недоступен",
                     "Не удалось загрузить курс. Ввести его вручную?") ==
                 QMessageBox::Yes)
          inputRate();
      } else
        rate->clear();
    });
  };
  QObject::connect(rub, &QPushButton::clicked, &w, [&] { display(false); });
  QObject::connect(usd, &QPushButton::clicked, &w, [&] {
    if (saved > 0)
      display(true);
    if (!saved || (!manual && date < QDate::currentDate()))
      fetch();
  });
  QObject::connect(updateRate, &QAction::triggered, &w, [&] {
    usd->setChecked(true);
    fetch();
  });
  QObject::connect(enterRate, &QAction::triggered, &w, inputRate);
  if (saved > 0 && settings.value("dollars").toBool())
    display(true);

  net->addAction("Открыть второй список", &w, [&] {
    QStringList args{"--second"};
    if (demo)
      args << "--demo";
    QProcess::startDetached(app.applicationFilePath(), args);
  });

  // A reply to an outgoing UDP request can traverse a stateful firewall.
  const QByteArray requestList("ShoppingList/1 GET");
  QUdpSocket request;
  QTimer deadline;
  deadline.setSingleShot(true);
  QObject::connect(&deadline, &QTimer::timeout, &w, [&] {
    request.close();
    notify("Нет ответа. Проверьте IP, порт и приём по сети.");
  });
  QObject::connect(&request, &QUdpSocket::readyRead, &w, [&] {
    while (request.hasPendingDatagrams()) {
      auto packet = request.receiveDatagram();
      if (packet.senderAddress() != request.peerAddress() ||
          packet.senderPort() != request.peerPort() ||
          packet.data().size() > Limits::maxUdpBytes ||
          !QJsonDocument::fromJson(packet.data()).isArray())
        continue;
      deadline.stop();
      request.close();
      receive({}, packet.data(), packet.senderAddress().toString());
      break;
    }
  });
  net->addAction("Запросить список по IP", &w, [&] {
    if (deadline.isActive()) {
      notify("Ожидаем ответ на предыдущий запрос");
      return;
    }
    const auto input = QInputDialog::getText(
        &w, "Запросить список", "IP и порт из окна отправителя (например, 192.168.1.25:53826)\n"
        "На его стороне должен быть включён приём по сети.").trimmed();
    if (input.isEmpty())
      return;
    const auto parts = input.split(':');
    QHostAddress host(parts.first());
    quint16 number = parts.last().toUShort();
    if (parts.size() != 2 || !number || host.protocol() != QAbstractSocket::IPv4Protocol ||
        host.toString() != parts.first() || host.isMulticast() ||
        host.isLoopback() || host == QHostAddress::AnyIPv4 || host == QHostAddress::Broadcast) {
      error("Введите IPv4 и порт через двоеточие.");
      return;
    }
    request.connectToHost(host, number);
    if (request.write(requestList) != requestList.size()) {
      request.close();
      error("Не удалось отправить запрос.");
      return;
    }
    deadline.start(Timing::listTimeoutMs);
    notify("Запрос отправлен. Подтвердите передачу в другом окне.");
  });
  QUdpSocket lan;
  auto incoming = net->addAction("Принимать списки по сети");
  incoming->setCheckable(true);
  auto endpoint = new QLabel;
  endpoint->setTextInteractionFlags(Qt::TextSelectableByMouse);
  status->addPermanentWidget(endpoint);
  QObject::connect(incoming, &QAction::triggered, &w, [&](bool enabled) {
    lan.close();
    endpoint->clear();
    if (!enabled)
      return;
    QStringList addresses;
    QHash<QString, QString> addressByLabel;
    for (const auto &iface : QNetworkInterface::allInterfaces()) {
      if (!iface.flags().testFlag(QNetworkInterface::IsUp) ||
          iface.flags().testFlag(QNetworkInterface::IsLoopBack))
        continue;
      for (const auto &entry : iface.addressEntries()) {
        const auto ip = entry.ip();
        if (ip.protocol() != QAbstractSocket::IPv4Protocol || ip.isLoopback())
          continue;
        const auto label = iface.humanReadableName() + " · " + ip.toString();
        addressByLabel.insert(label, ip.toString());
        if (iface.name() == "eth0")
          addresses.prepend(label);
        else
          addresses.append(label);
      }
    }
    if (addresses.isEmpty()) {
      incoming->setChecked(false);
      error("Нет доступного IPv4-адреса сети.");
      return;
    }
    const QString label =
        QInputDialog::getItem(&w, "Приём по сети",
                              "Выберите адрес этого компьютера в доверенной "
                              "сети.\nСписки передаются без шифрования.",
                              addresses, 0, false);
    const auto selected = addressByLabel.value(label);
    if (selected.isEmpty()) {
      incoming->setChecked(false);
      return;
    }
    if (!lan.bind(QHostAddress(selected), socket.localPort(),
                  QUdpSocket::DontShareAddress)) {
      incoming->setChecked(false);
      error("Не удалось включить приём. " + lan.errorString());
      return;
    }
    endpoint->setText(label + ":" + QString::number(lan.localPort()));
    notify("Приём включён. IP и порт указаны справа.");
  });
  QObject::connect(&lan, &QUdpSocket::readyRead, &w, [&] {
    while (lan.hasPendingDatagrams()) {
      auto packet = lan.receiveDatagram();
      if (packet.data() == requestList) {
        if (!w.isEnabled() || QApplication::activeModalWidget())
          continue;
        const QString peer = packet.senderAddress().toString();
        if (QMessageBox::question(&w, "Запрос списка",
              QString("Отправить весь список на %1? Передача без шифрования.").arg(peer),
              QMessageBox::Yes | QMessageBox::No, QMessageBox::No) != QMessageBox::Yes)
          continue;
        const auto bytes = snapshot(items);
        if (bytes.isEmpty() || bytes == "[]" || bytes.size() > Limits::maxUdpBytes)
          error("Для передачи нужен непустой список до 60 000 байт.");
        else if (lan.writeDatagram(bytes, packet.senderAddress(), packet.senderPort()) != bytes.size())
          error("Не удалось ответить на запрос.");
        else
          notify("Ответ отправлен. Подтвердите импорт у получателя.");
        continue;
      }
      if (packet.data().size() <= Limits::maxUdpBytes &&
          QJsonDocument::fromJson(packet.data()).isArray())
        receive({}, packet.data(), packet.senderAddress().toString());
    }
  });
  auto transfer = net->addAction("Поделиться списком", &w, [&] {
    if (sendList(&w, socket, registry, snapshot(items)))
      notify("Список отправлен. Доставка не подтверждена.");
  });
  QObject::connect(&socket, &QUdpSocket::readyRead, &w, [&] {
    while (socket.hasPendingDatagrams()) {
      auto packet = socket.receiveDatagram();
      if (packet.senderAddress().isLoopback() &&
          packet.data().size() <= Limits::maxUdpBytes &&
          QJsonDocument::fromJson(packet.data()).isArray())
        receive({}, packet.data(), QString("ID %1").arg(packet.senderPort()));
    }
  });
  if (test && app.arguments().contains("--preview")) {
    QSqlQuery().exec("INSERT INTO items(name,category,quantity,bought,price) "
                     "VALUES('Молоко','Молочные "
                     "продукты',2,1,8990),('Хлеб','Выпечка',1,0,5490),('Яблоки'"
                     ",'Фрукты',3,0,14990),('Бананы','Фрукты',1,1,12990)");
    reload();
    w.show();
    app.processEvents();
    w.grab().save("budget.png");
    category->setCurrentText("Фрукты");
    app.processEvents();
    w.grab().save("category.png");
    category->setCurrentIndex(0);
    saveRate(90, QDate::currentDate(), true);
    app.processEvents();
    w.grab().save("usd.png");
    display(false);
    QSqlQuery().exec("DELETE FROM items");
    reload();
  }
  if (test) {
    if (switchTheme->text() != "Тёмная тема")
      return 26;
    switchTheme->trigger();
    if (switchTheme->text() != "Светлая тема" || !settings.value("dark").toBool())
      return 27;
    switchTheme->trigger();
    if (switchTheme->text() != "Тёмная тема" || settings.value("dark").toBool())
      return 28;
    bool opened = false;
    QTimer::singleShot(0, &w, [&] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!dialog)
        return;

      opened = dialog->findChild<QComboBox *>("recipients") &&
               dialog->windowTitle() == "Поделиться списком";
      dialog->reject();
    });
    transfer->trigger();
    if (!opened)
      return 12;
    if (!writeItem(QSqlDatabase::database(), {"Яблоко", "Фрукты", 2, false, 9000}) ||
        !writeItem(QSqlDatabase::database(), {"Груша", "Фрукты", 1, true, 4500}) ||
        !writeItem(QSqlDatabase::database(), {"Рис", "Крупы", 1, false, 9000}))
      return 30;
    reload();
    category->setCurrentText("Фрукты");
    pending->setChecked(true);
    search->setText("Рис");
    if (filter.rowCount() || summary->m_total != 2 || summary->m_done != 1 ||
        budget->m_total != 22500 || budget->m_paid != 4500 || budget->m_listTotal != 31500)
      return 31;
    saveRate(90, QDate::currentDate(), true);
    if (budget->m_total != 250 || budget->m_paid != 50 || budget->m_listTotal != 350)
      return 32;
    display(false);
    pending->setChecked(false);
    search->clear();
    category->setCurrentIndex(0);
    if (summary->m_total != 3 || budget->m_total != 31500)
      return 33;
    category->setCurrentText("Фрукты");
    if (!QSqlQuery().exec("DELETE FROM items"))
      return 34;
    reload();
    if (category->currentIndex() != 0 || budget->m_total || summary->m_total)
      return 35;
    Item x{"Молоко", "Напитки", 2, false, 8990};
    auto db = QSqlDatabase::database();
    if (!writeItem(db, x) || !items.reload() || items.rowCount() != 1)
      return 2;
    if (items.at(0).amount() != 17980 ||
        items.index(0, 6).data(Qt::EditRole).toLongLong() != 17980)
      return 14;
    saveRate(90, QDate::currentDate(), true);
    if (items.index(0, 5).data().toString() != "$1.00" ||
        budget->m_total != 200 || items.at(0).price != 8990)
      return 22;
    rub->click();
    if (budget->m_total != 17980 || items.m_rate != 0)
      return 23;
    usd->click();
    if (budget->m_total != 200)
      return 24;
    rub->click();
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
      auto users = dialog->findChild<QComboBox *>("recipients");
      auto send = dialog->findChild<QPushButton *>("sendList");
      if (!users || !send) {
        dialog->reject();
        return;
      }
      if (app.arguments().contains("--preview"))
        dialog->grab().save("share-id.png");
      detected = users->currentText().toInt() == receiver.localPort() &&
                 send->isEnabled();
      users->setEditText(QString::number(sender.localPort()));
      conflict = !send->isEnabled();
      users->setEditText("0");
      conflict = conflict && !send->isEnabled();
      users->setEditText(QString::number(receiver.localPort()));
      send->click();
      if (dialog->isVisible())
        dialog->reject();
    });
    if (!sendList(&w, sender, dir, bytes) || !detected || !conflict ||
        !receiver.waitForReadyRead(2000) ||
        receiver.receiveDatagram().data() != bytes)
      return 8;

    peer.reset();
    if (app.arguments().contains("--preview"))
      theme(true);
    bool invalid = false;
    QTimer::singleShot(0, &w, [&] {
      auto dialog = qobject_cast<QDialog *>(QApplication::activeModalWidget());
      if (!dialog)
        return;
      dialog->findChild<QPushButton *>("manual")->setChecked(true);
      if (app.arguments().contains("--preview"))
        dialog->grab().save("share-ip.png");
      auto submit = dialog->findChild<QPushButton *>("sendList");
      auto ip = dialog->findChild<QLineEdit *>("ip");
      auto port = dialog->findChild<QLineEdit *>("port");
      ip->setText("127.0.0.1");
      port->setText("65536");
      invalid = !submit->isEnabled();
      ip->setText("300.1.2.3");
      port->setText(QString::number(receiver.localPort()));
      invalid = invalid && !submit->isEnabled();
      ip->setText("127.0.0.1");
      submit->click();
      if (dialog->isVisible())
        dialog->reject();
    });
    if (!sendList(&w, sender, dir, bytes) || !invalid ||
        !receiver.waitForReadyRead(2000) ||
        receiver.receiveDatagram().data() != bytes)
      return 13;

    auto invalidPrice = bytes;
    invalidPrice.replace("8990", "0");
    if (QtConcurrent::run(worker, path, QString(), invalidPrice)
            .result()
            .isEmpty())
      return 15;
    auto bad = bytes.chopped(1) + ",{}]";
    if (QtConcurrent::run(worker, path, QString(), bad).result().isEmpty() ||
        !items.reload() || items.rowCount() != 1)
      return 5;
    if (!QtConcurrent::run(worker, path, QString(), bytes).result().isEmpty() ||
        !items.reload() || items.rowCount() != 1 || items.at(0).quantity != 4)
      return 6;
    reload();
    if (budget->m_total != 35960 || budget->m_paid != 35960)
      return 16;
    if (!QSqlQuery().exec("DELETE FROM items") || !items.reload() ||
        items.rowCount())
      return 7;
    w.show();
    app.processEvents();
    return 0;
  }

  QSqlQuery version("PRAGMA user_version");
  bool migrated = version.next() && version.value(0).toInt() == 1;
  version.finish();
  if (migrated) {
    status->showMessage("Для прежних товаров указаны примерные цены. Проверьте "
                        "их через «Изменить».");
    QSqlQuery().exec("PRAGMA user_version=2");
  } else
    notify("Автосохранение включено");
  w.show();
  if (app.arguments().contains("--transfer"))
    QTimer::singleShot(0, transfer, &QAction::trigger);
  int code = app.exec();
  watcher.waitForFinished();
  settings.setValue("geometry", w.saveGeometry());
  return code;
}
