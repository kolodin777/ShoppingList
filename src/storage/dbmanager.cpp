#include "dbmanager.h"
#include "core/constants.h"
bool initialize(QString path) {
  auto db = QSqlDatabase::addDatabase("QSQLITE");
  db.setDatabaseName(path);
  if (!db.open() || !db.transaction())
    return false;
  QSqlQuery q(db);
  if (!q.exec(
          QString("CREATE TABLE IF NOT EXISTS items(id INTEGER PRIMARY KEY "
          "AUTOINCREMENT,name TEXT NOT NULL,category TEXT NOT NULL,quantity "
          "INTEGER CHECK(quantity BETWEEN 1 AND %1),bought INTEGER DEFAULT "
          "0,price INTEGER NOT NULL CHECK(typeof(price)='integer' AND price "
          "BETWEEN 1 AND %2))").arg(Limits::maxQuantity).arg(Limits::maxPriceKopecks)))
    return false;
  if (!db.record("items").contains("price")) {
    // Only the original demo rows receive estimated prices automatically.
    if (!q.exec(QString("ALTER TABLE items ADD COLUMN price INTEGER "
                "CHECK(typeof(price)='integer' AND price BETWEEN 1 AND "
                "%1 OR price IS NULL)").arg(Limits::maxPriceKopecks)))
      return false;
    QFile sample(":/starter.json");
    if (!sample.open(QIODevice::ReadOnly))
      return false;
    auto a = QJsonDocument::fromJson(sample.readAll()).array();
    a.append(QJsonObject{{"name", "Гречневая крупа"}, {"priceKopecks", 8990}});
    for (auto row : a) {
      auto obj = row.toObject();
      q.prepare("UPDATE items SET price=? WHERE name=?");
      q.addBindValue(obj["priceKopecks"].toInt());
      q.addBindValue(obj["name"].toString());
      if (!q.exec())
        return false;
    }
    if (!q.exec("SELECT id,name FROM items WHERE price IS NULL"))
      return false;
    QList<QPair<int, QString>> missing;
    while (q.next())
      missing.append({q.value(0).toInt(), q.value(1).toString()});
    q.finish();
    for (const auto &row : missing) {
      bool ok = false;
      double value = QInputDialog::getDouble(
          nullptr, "Укажите цену", row.second + " · цена за единицу, ₽", 1,
          0.01, Limits::maxPriceKopecks / double(Money::minorUnitsPerMajor), 2, &ok);
      if (!ok) {
        db.rollback();
        return false;
      }
      q.prepare("UPDATE items SET price=? WHERE id=?");
      q.addBindValue(qRound(value * Money::minorUnitsPerMajor));
      q.addBindValue(row.first);
      if (!q.exec())
        return false;
    }
    for (auto op : QStringList{"INSERT", "UPDATE"})
      if (!q.exec(QString("CREATE TRIGGER require_price_%1 BEFORE %1 ON items "
                          "WHEN NEW.price IS NULL BEGIN SELECT "
                          "RAISE(ABORT,'Price required'); END")
                      .arg(op)))
        return false;
    if (!q.exec("PRAGMA user_version=1"))
      return false;
  }
  if (!q.exec("CREATE VIEW IF NOT EXISTS shopping_summary AS SELECT "
              "id,name,category,quantity,bought,price,price*quantity AS amount "
              "FROM items"))
    return false;
  return db.commit();
}
bool writeItem(QSqlDatabase db, const Item &x, int id) {
  QSqlQuery q(db);
  q.prepare(id ? "UPDATE items SET "
                 "name=?,category=?,quantity=?,bought=?,price=? WHERE id=?"
               : "INSERT INTO items(name,category,quantity,bought,price) "
                 "VALUES(?,?,?,?,?)");
  q.addBindValue(x.name);
  q.addBindValue(x.category);
  q.addBindValue(x.quantity);
  q.addBindValue(int(x.bought));
  q.addBindValue(x.price);
  if (id)
    q.addBindValue(id);
  return q.exec() && q.numRowsAffected() == 1;
}
QString saveAndMerge(QSqlDatabase db, const Item &item, int id) {
  if (!db.transaction())
    return db.lastError().text();
  QString issue = writeItem(db, item, id)
                      ? mergeDuplicates(db)
                      : QString("Не удалось сохранить товар.");
  if (issue.isEmpty() && !db.commit())
    issue = db.lastError().text();
  if (!issue.isEmpty())
    db.rollback();
  return issue;
}

QByteArray snapshot(const Items &items) {
  QJsonArray a;
  for (int i = 0; i < items.rowCount(); ++i)
    a.append(items.at(i).json());
  return QJsonDocument(a).toJson(QJsonDocument::Compact);
}
// The caller owns the transaction. Preserve the oldest row and its spelling.
QString mergeDuplicates(QSqlDatabase db) {
  using Key = std::tuple<QString, QString, int, bool>;
  struct Group {
    qint64 id;
    int count;
  };
  QMap<Key, Group> groups;
  QList<qint64> redundant;
  QSet<qint64> changed;
  QSqlQuery q(db);
  if (!q.exec("SELECT id,name,category,price,bought,quantity FROM items ORDER "
              "BY id"))
    return q.lastError().text();
  while (q.next()) {
    auto id = q.value(0).toLongLong();
    Key key{q.value(1).toString().simplified().toCaseFolded(),
            q.value(2).toString().simplified().toCaseFolded(),
            q.value(3).toInt(), q.value(4).toBool()};
    int n = q.value(5).toInt();
    auto it = groups.find(key);
    if (it == groups.end()) {
      groups.insert(key, {id, n});
      continue;
    }
    if (n > Limits::maxQuantity - it->count)
      return QString("«%1» — после объединения получится больше 99 999 единиц. "
                     "Изменения отменены.")
          .arg(q.value(1).toString());
    it->count += n;
    changed.insert(it->id);
    redundant.append(id);
  }
  if (q.lastError().isValid())
    return q.lastError().text();
  q.finish();
  if (redundant.isEmpty())
    return {};
  if (!q.prepare("UPDATE items SET quantity=? WHERE id=?"))
    return q.lastError().text();
  for (auto group : groups)
    if (changed.contains(group.id)) {
      q.bindValue(0, group.count);
      q.bindValue(1, group.id);
      if (!q.exec() || q.numRowsAffected() != 1)
        return "Не удалось обновить количество.";
    }
  if (!q.prepare("DELETE FROM items WHERE id=?"))
    return q.lastError().text();
  for (auto id : redundant) {
    q.bindValue(0, id);
    if (!q.exec() || q.numRowsAffected() != 1)
      return "Не удалось объединить повторы.";
  }
  return {};
}
QString importData(QPromise<QString> &progress, QString path, QString file,
                   QByteArray bytes) {
  progress.setProgressRange(0, 100);
  if (!file.isEmpty()) {
    QFile input(file);
    if (!input.open(QIODevice::ReadOnly))
      return input.errorString();
    bytes = input.read(Limits::maxJsonBytes + 1);
  }
  if (bytes.size() > Limits::maxJsonBytes)
    return "Файл больше 16 МБ";
  auto doc = QJsonDocument::fromJson(bytes);
  if (!doc.isArray() || doc.array().isEmpty())
    return "Ожидается непустой массив JSON";
  auto a = doc.array();
  auto db = QSqlDatabase::addDatabase("QSQLITE", "worker");
  db.setDatabaseName(path);
  if (!db.open() || !db.transaction())
    return db.lastError().text();
  for (int i = 0; i < a.size(); i++) {
    auto obj = a[i].toObject();
    Item x{obj["name"].toString().trimmed(),
           obj["category"].toString().trimmed(), obj["quantity"].toInt(),
           obj["bought"].toBool(), obj["priceKopecks"].toInt()};
    if (x.price < 1 || x.price > Limits::maxPriceKopecks) {
      db.rollback();
      return QString("Позиция %1. Укажите цену в копейках от 1 до 99 999 999 в "
                     "поле priceKopecks. Импорт отменён.")
          .arg(i + 1);
    }
    if (x.name.isEmpty() || x.category.isEmpty() || x.name.size() > Limits::maxNameLength ||
        x.category.size() > Limits::maxCategoryLength || x.quantity < 1 || x.quantity > Limits::maxQuantity ||
        !obj["bought"].isBool() || !writeItem(db, x)) {
      db.rollback();
      return QString("Ошибка в позиции %1 или база занята. Импорт отменён.")
          .arg(i + 1);
    }
    progress.setProgressValue(int(100LL * (i + 1) / a.size()));
  }
  auto issue = mergeDuplicates(db);
  if (!issue.isEmpty()) {
    db.rollback();
    return issue;
  }
  if (!db.commit())
    return db.lastError().text();
  return {};
}
void worker(QPromise<QString> &p, QString path, QString file,
            QByteArray bytes) {
  auto result = importData(p, path, file, bytes);
  if (QSqlDatabase::contains("worker"))
    QSqlDatabase::removeDatabase("worker");
  p.addResult(result);
}

bool seedFirstList() {
  auto db = QSqlDatabase::database();
  QSqlQuery check(db);
  // AUTOINCREMENT remembers even deleted rows, so clearing the list is
  // permanent.
  if (!check.exec("SELECT EXISTS(SELECT 1 FROM sqlite_sequence WHERE "
                  "name='items') OR EXISTS(SELECT 1 FROM items)") ||
      !check.next())
    return false;
  if (check.value(0).toBool())
    return true;
  check.finish();
  QFile file(":/starter.json");
  if (!file.open(QIODevice::ReadOnly))
    return false;
  const auto rows = QJsonDocument::fromJson(file.readAll()).array();
  if (rows.isEmpty() || !db.transaction())
    return false;
  for (const auto &row : rows) {
    auto o = row.toObject();
    if (!writeItem(db,
                   {o["name"].toString(), o["category"].toString(),
                    o["quantity"].toInt(), false, o["priceKopecks"].toInt()})) {
      db.rollback();
      return false;
    }
  }
  if (db.commit())
    return true;
  db.rollback();
  return false;
}
