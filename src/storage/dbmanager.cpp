#include "dbmanager.h"
bool initialize(QString path) {
  auto db = QSqlDatabase::addDatabase("QSQLITE");
  db.setDatabaseName(path);
  if (!db.open() || !db.transaction())
    return false;
  QSqlQuery q(db);
  if (!q.exec(
          "CREATE TABLE IF NOT EXISTS items(id INTEGER PRIMARY KEY "
          "AUTOINCREMENT,name TEXT NOT NULL,category TEXT NOT NULL,quantity "
          "INTEGER CHECK(quantity BETWEEN 1 AND 99999),bought INTEGER DEFAULT "
          "0,price INTEGER NOT NULL CHECK(typeof(price)='integer' AND price "
          "BETWEEN 1 AND 99999999))"))
    return false;
  if (!db.record("items").contains("price")) {
    // Only the original demo rows receive estimated prices automatically.
    if (!q.exec("ALTER TABLE items ADD COLUMN price INTEGER "
                "CHECK(typeof(price)='integer' AND price BETWEEN 1 AND "
                "99999999 OR price IS NULL)"))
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
          0.01, 999999.99, 2, &ok);
      if (!ok) {
        db.rollback();
        return false;
      }
      q.prepare("UPDATE items SET price=? WHERE id=?");
      q.addBindValue(qRound(value * 100));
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
QByteArray snapshot(const Items &items) {
  QJsonArray a;
  for (int i = 0; i < items.rowCount(); ++i)
    a.append(items.at(i).json());
  return QJsonDocument(a).toJson(QJsonDocument::Compact);
}
QString importData(QPromise<QString> &progress, QString path, QString file,
                   QByteArray bytes) {
  progress.setProgressRange(0, 100);
  if (!file.isEmpty()) {
    QFile input(file);
    if (!input.open(QIODevice::ReadOnly))
      return input.errorString();
    bytes = input.read(16000001);
  }
  if (bytes.size() > 16000000)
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
    if (x.price < 1 || x.price > 99999999) {
      db.rollback();
      return QString("Позиция %1. Укажите цену в копейках от 1 до 99 999 999 в "
                     "поле priceKopecks. Импорт отменён.")
          .arg(i + 1);
    }
    if (x.name.isEmpty() || x.category.isEmpty() || x.name.size() > 100 ||
        x.category.size() > 60 || x.quantity < 1 || x.quantity > 99999 ||
        !obj["bought"].isBool() || !writeItem(db, x)) {
      db.rollback();
      return QString("Ошибка в позиции %1 или база занята. Импорт отменён.")
          .arg(i + 1);
    }
    progress.setProgressValue(int(100LL * (i + 1) / a.size()));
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
