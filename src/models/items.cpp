#include "items.h"
#include "core/constants.h"
QString money(qint64 k, bool dollars) {
  auto rub = QString::number(k / Money::minorUnitsPerMajor);
  for (int i = rub.size() - 3; i > 0; i -= 3)
    rub.insert(i, QChar(0x202f));
  return (dollars ? "$" : "") + rub +
         QString(dollars ? ".%1" : ",%1 ₽").arg(k % Money::minorUnitsPerMajor, 2, 10, QChar('0'));
}
Items::Items() {
  setTable("shopping_summary");
  setSort(Category, Qt::AscendingOrder);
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
  return {r.value(Name).toString(), r.value(Category).toString(), r.value(Quantity).toInt(),
          r.value(Bought).toBool(), r.value(Price).toInt()};
}
QVariant Items::data(const QModelIndex &i, int role) const {
  if (i.column() >= Price) {
    if (role == Qt::DisplayRole) {
      auto item = at(i.row());
      return money(i.column() == Price ? converted(item.price, m_rate)
                                   : item.amount(m_rate), m_rate > 0);
    }
    if (role == Qt::TextAlignmentRole)
      return int(Qt::AlignRight | Qt::AlignVCenter);
    if (role == Qt::FontRole && i.column() == Amount) {
      QFont f;
      f.setWeight(QFont::DemiBold);
      return f;
    }
    if (role == Qt::ToolTipRole)
      return data(i, Qt::DisplayRole);
  }
  if (role == Qt::TextAlignmentRole && (i.column() == Quantity || i.column() == Bought))
    return int(Qt::AlignCenter);
  if (i.column() == Bought && role == Qt::DisplayRole)
    return QSqlTableModel::data(i, role).toBool() ? "✓  Да" : "○  Нет";
  if (role == Qt::FontRole &&
      QSqlTableModel::data(index(i.row(), Bought), Qt::DisplayRole).toBool()) {
    QFont f;
    f.setStrikeOut(i.column() == Name);
    return f;
  }
  return QSqlTableModel::data(i, role);
}
void Filter::refresh() { invalidate(); }
bool Filter::filterAcceptsRow(int row, const QModelIndex &) const {
  auto x = static_cast<Items *>(sourceModel())->at(row);
  return x.name.contains(m_text, Qt::CaseInsensitive) &&
         (m_group.isEmpty() || x.category == m_group) && (!m_pending || !x.bought);
}
