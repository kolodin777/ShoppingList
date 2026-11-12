#pragma once
#include <QtSql>
#include <QtWidgets>
struct Item {
  QString name, category;
  int quantity;
  bool bought;
  QJsonObject json() const {
    return {{"name", name},
            {"category", category},
            {"quantity", quantity},
            {"bought", bought}};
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
