#include "items.h"
Items::Items() {
  setTable("items");
  setSort(2, Qt::AscendingOrder);
  QStringList headers = {"ID", "Товар", "Категория", "Кол-во", "Куплено"};
  for (int i = 0; i < 5; i++)
    setHeaderData(i, Qt::Horizontal, headers[i]);
}
bool Items::reload() {
  if (!select())
    return false;
  while (canFetchMore())
    fetchMore();
  return true;
}
Item Items::at(int i) const {
  auto r = record(i);
  return {r.value(1).toString(), r.value(2).toString(), r.value(3).toInt(),
          r.value(4).toBool()};
}
QVariant Items::data(const QModelIndex &i, int role) const {
  if (i.column() == 4 && role == Qt::DisplayRole)
    return QSqlTableModel::data(i, role).toBool() ? "✓  Да" : "○  Нет";
  if (role == Qt::FontRole &&
      QSqlTableModel::data(index(i.row(), 4), Qt::DisplayRole).toBool()) {
    QFont f;
    f.setStrikeOut(i.column() == 1);
    return f;
  }
  return QSqlTableModel::data(i, role);
}
void Filter::refresh() { invalidate(); }
bool Filter::filterAcceptsRow(int row, const QModelIndex &) const {
  auto x = static_cast<Items *>(sourceModel())->at(row);
  return x.name.contains(text, Qt::CaseInsensitive) &&
         (group.isEmpty() || x.category == group) && (!pending || !x.bought);
}
