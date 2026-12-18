#include "storage/dbmanager.h"
#include <QtConcurrent>
int main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  QTemporaryDir dir;
  if (!dir.isValid())
    return 1;
  QString path = dir.filePath("test.db");
  if (!initialize(path))
    return 2;
  if (writeItem(QSqlDatabase::database(), {"Test", "Food", 1, false, 0}))
    return 3;
  QJsonArray a;
  for (int i = 0; i < 1000; i++)
    a.append(Item{"Tea", "Food", 1, false, 4900}.json());
  auto job =
      QtConcurrent::run(worker, path, QString(), QJsonDocument(a).toJson());
  job.waitForFinished();

  if (!job.result().isEmpty() || job.progressValue() != 100)
    return 4;
  Items rows;
  if (!rows.reload() || rows.rowCount() != 1 || rows.at(0).quantity != 1000)
    return 5;
  auto add = [&](QJsonArray batch) {
    return QtConcurrent::run(worker, path, QString(),
                             QJsonDocument(batch).toJson())
        .result();
  };
  if (!add({Item{" tea ", "FOOD", 2, false, 4900}.json(),
            Item{"Tea", "Food", 1, true, 4900}.json(),
            Item{"Tea", "Food", 2, false, 5000}.json(),
            Item{"Tea", "Drinks", 3, false, 4900}.json()})
           .isEmpty())
    return 6;
  auto valid = [&] {
    QSqlQuery q(
        "SELECT count(*),sum(quantity),sum(quantity*price),max(quantity) FROM "
        "items");
    return q.next() && q.value(0).toInt() == 4 && q.value(1).toInt() == 1008 &&
           q.value(2).toInt() == 1008 * 4900 + 200 &&
           q.value(3).toInt() == 1002;
  };
  if (!valid())
    return 7;
  if (add({Item{"Tea", "Food", 99999, false, 4900}.json()}).isEmpty() ||
      !valid())
    return 8;
  auto db = QSqlDatabase::database();
  if (!QSqlQuery().exec("DELETE FROM items"))
    return 9;
  Item buns{"Buns", "Bakery", 4, false, 3590};
  if (!saveAndMerge(db, buns).isEmpty() ||
      !saveAndMerge(db, {" buns ", "BAKERY", 2, false, 3590}).isEmpty() ||
      !rows.reload() || rows.rowCount() != 1 || rows.at(0).quantity != 6)
    return 10;
  rows.m_rate = 83.3;
  if (rows.index(0, 5).data().toString() != "$0.43" ||
      rows.index(0, 6).data().toString() != "$2.58")
    return 11;
  buns.bought = true;
  if (!saveAndMerge(db, buns).isEmpty() || !rows.reload() || rows.rowCount() != 2)
    return 12;
  QSqlQuery last("SELECT max(id) FROM items");
  if (!last.next())
    return 13;
  int key = last.value(0).toInt();
  last.finish();
  buns.bought = false;
  buns.quantity = 99999;
  if (saveAndMerge(db, buns, key).isEmpty() || !rows.reload() ||
      rows.rowCount() != 2 || rows.at(0).quantity + rows.at(1).quantity != 10)
    return 14;
  buns.quantity = 4;
  if (!saveAndMerge(db, buns, key).isEmpty() || !rows.reload() ||
      rows.rowCount() != 1 || rows.at(0).quantity != 10)
    return 15;
  return 0;
}
