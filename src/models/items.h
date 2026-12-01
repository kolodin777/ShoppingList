#pragma once
#include <QtSql>
#include <QtWidgets>
QString money(qint64 kopecks);
struct Item {
  QString name, category;
  int quantity;
  bool bought;
  int price = 0;
  qint64 amount() const { return qint64(price) * quantity; }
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
  Items();
  bool reload();
  Item at(int i) const;
  QVariant data(const QModelIndex &i, int role) const override;
};
class Filter : public QSortFilterProxyModel {
public:
  QString text, group;
  bool pending = false;
  void refresh();
  bool filterAcceptsRow(int row, const QModelIndex &) const override;
};
