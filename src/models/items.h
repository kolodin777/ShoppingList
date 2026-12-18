#pragma once
#include <QtSql>
#include <QtWidgets>
QString money(qint64 minor, bool dollars = false);
inline qint64 converted(qint64 kopecks, double rate) {
  return rate > 0 ? qRound64(kopecks / rate) : kopecks;
}
struct Item {
  QString name, category;
  int quantity;
  bool bought;
  int price = 0;
  qint64 amount(double rate = 0) const {
    return converted(price, rate) * quantity;
  }
  QJsonObject json() const {
    return {{"name", name},
            {"category", category},
            {"quantity", quantity},
            {"bought", bought},
            {"priceKopecks", price}};
  }
};
class Items : public QSqlTableModel {
public:
  // Column order in the shopping_summary view.
  enum Column { Id, Name, Category, Quantity, Bought, Price, Amount };
  double m_rate = 0;
  Items();
  bool reload();
  Item at(int i) const;
  QVariant data(const QModelIndex &i, int role) const override;
};
class Filter : public QSortFilterProxyModel {
public:
  QString m_text, m_group;
  bool m_pending = false;
  void refresh();
  bool filterAcceptsRow(int row, const QModelIndex &) const override;
};
