#include "items.h"
QString money(qint64 k, bool dollars) {
  auto rub = QString::number(k / 100);
  for (int i = rub.size() - 3; i > 0; i -= 3)
    rub.insert(i, QChar(0x202f));
  return (dollars ? "$" : "") + rub +
         QString(dollars ? ".%1" : ",%1 ₽").arg(k % 100, 2, 10, QChar('0'));
}
Items::Items() {
  setTable("shopping_summary");
  setSort(2, Qt::AscendingOrder);
  QStringList headers = {"ID",      "Товар", "Категория", "Кол-во",
                         "Куплено", "Цена",  "Сумма"};
  for (int i = 0; i < headers.size(); i++)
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
          r.value(4).toBool(), r.value(5).toInt()};
}
QVariant Items::data(const QModelIndex &i, int role) const {
  if (i.column() >= 5) {
    if (role == Qt::DisplayRole) {
      auto item = at(i.row());
      return money(i.column() == 5 ? converted(item.price, rate)
                                   : item.amount(rate), rate > 0);
    }
    if (role == Qt::TextAlignmentRole)
      return int(Qt::AlignRight | Qt::AlignVCenter);
    if (role == Qt::FontRole && i.column() == 6) {
      QFont f;
      f.setWeight(QFont::DemiBold);
      return f;
    }
    if (role == Qt::ToolTipRole)
      return data(i, Qt::DisplayRole);
  }
  if (role == Qt::TextAlignmentRole && (i.column() == 3 || i.column() == 4))
    return int(Qt::AlignCenter);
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
