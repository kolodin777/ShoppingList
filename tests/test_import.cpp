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
  QSqlQuery q("SELECT count(*) FROM items");
  return !job.result().isEmpty() || job.progressValue() != 100 || !q.next() ||
         q.value(0).toInt() != 1000;
}
