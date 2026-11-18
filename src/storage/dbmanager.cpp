#include "dbmanager.h"
bool initialize(QString path) {
  auto db = QSqlDatabase::addDatabase("QSQLITE");
  db.setDatabaseName(path);
  return db.open() &&
         QSqlQuery().exec("CREATE TABLE IF NOT EXISTS items(id INTEGER PRIMARY "
                          "KEY AUTOINCREMENT,name TEXT NOT NULL,category TEXT "
                          "NOT NULL,quantity INTEGER CHECK(quantity BETWEEN 1 "
                          "AND 99999),bought INTEGER DEFAULT 0)");
}
bool writeItem(QSqlDatabase db, const Item &x, int id) {
  QSqlQuery q(db);
  q.prepare(
      id ? "UPDATE items SET name=?,category=?,quantity=?,bought=? WHERE id=?"
         : "INSERT INTO items(name,category,quantity,bought) VALUES(?,?,?,?)");
  q.addBindValue(x.name);
  q.addBindValue(x.category);
  q.addBindValue(x.quantity);
  q.addBindValue(int(x.bought));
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
           obj["bought"].toBool()};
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
    if (!writeItem(db, {o["name"].toString(), o["category"].toString(),
                        o["quantity"].toInt(), false})) {
      db.rollback();
      return false;
    }
  }
  if (db.commit())
    return true;
  db.rollback();
  return false;
}
