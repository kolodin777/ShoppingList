#ifndef SHOPPINGMODEL_H
#define SHOPPINGMODEL_H

#include <QAbstractTableModel>
#include <QList>
#include <QColor>

struct ShoppingItem {
    QString name;
    int quantity;
    double price;
    QString category;
    bool purchased;
};

class ShoppingModel : public QAbstractTableModel
{
    Q_OBJECT
public:
    explicit ShoppingModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value, int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QVariant headerData(int section, Qt::Orientation orientation, int role = Qt::DisplayRole) const override;

    void addItem(const ShoppingItem &item);
    void removeItem(int row);

    // Считает сумму ВСЕХ товаров (план)
    double totalCost() const;

    // Считает сумму только КУПЛЕННЫХ товаров (факт)
    double purchasedCost() const;

private:
    QList<ShoppingItem> m_items;
};

#endif // SHOPPINGMODEL_H