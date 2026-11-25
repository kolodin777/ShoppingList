#include "shoppingmodel.h"
#include <QBrush>
#include <QFont>

ShoppingModel::ShoppingModel(QObject *parent) : QAbstractTableModel(parent) {}

int ShoppingModel::rowCount(const QModelIndex &) const { return m_items.size(); }
int ShoppingModel::columnCount(const QModelIndex &) const { return 5; }

QVariant ShoppingModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_items.size()) return QVariant();
    const ShoppingItem &item = m_items[index.row()];

    if (role == Qt::DisplayRole) {
        switch (index.column()) {
        case 0: return item.name;
        case 1: return item.quantity;
        case 2: return QString::number(item.price, 'f', 2) + " руб.";
        case 3: return QString::number(item.quantity * item.price, 'f', 2) + " руб.";
        case 4: return QVariant();
        }
    }
    else if (role == Qt::CheckStateRole && index.column() == 4) {
        return item.purchased ? Qt::Checked : Qt::Unchecked;
    }
    else if (role == Qt::BackgroundRole && item.purchased) {
        return QBrush(QColor(153, 204, 153));
    }
    else if (role == Qt::ForegroundRole && item.purchased) {
        return QBrush(Qt::black);
    }
    else if (role == Qt::FontRole && item.purchased) {
        QFont f;
        f.setStrikeOut(true);
        return f;
    }
    return QVariant();
}

bool ShoppingModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || index.row() >= m_items.size()) return false;

    if (role == Qt::CheckStateRole && index.column() == 4) {
        m_items[index.row()].purchased = (value.toInt() == Qt::Checked);
        emit dataChanged(index, index);
        return true;
    }
    return false;
}

Qt::ItemFlags ShoppingModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags flags = QAbstractTableModel::flags(index);
    if (index.column() == 4) flags |= Qt::ItemIsUserCheckable;
    return flags;
}

QVariant ShoppingModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (role == Qt::DisplayRole && orientation == Qt::Horizontal) {
        switch (section) {
        case 0: return "Товар";
        case 1: return "Кол-во";
        case 2: return "Цена";
        case 3: return "Сумма";
        case 4: return "Куплено";
        }
    }
    return QVariant();
}

void ShoppingModel::addItem(const ShoppingItem &item)
{
    beginInsertRows(QModelIndex(), rowCount(), rowCount());
    m_items.append(item);
    endInsertRows();
}

void ShoppingModel::removeItem(int row)
{
    if (row < 0 || row >= m_items.size()) return;
    beginRemoveRows(QModelIndex(), row, row);
    m_items.removeAt(row);
    endRemoveRows();
}

double ShoppingModel::totalCost() const
{
    double total = 0;
    for (const auto &item : m_items) {
        total += (item.quantity * item.price);
    }
    return total;
}

double ShoppingModel::purchasedCost() const
{
    double total = 0;
    for (const auto &item : m_items) {
        if (item.purchased) {
            total += (item.quantity * item.price);
        }
    }
    return total;
}