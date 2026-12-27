#pragma once

#include <QAbstractListModel>

#include <algorithm>

namespace Orla
{
// A list of values with an "id". A new list only touches the rows that are different, so what is on the screen moves
// and changes instead of being built again. QML reads each value as "entry".
template <typename Item>
class ItemModel : public QAbstractListModel
{
public:
    using QAbstractListModel::QAbstractListModel;

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override
    {
        return parent.isValid() ? 0 : static_cast<int>(m_items.size());
    }
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override
    {
        return role == Qt::UserRole && checkIndex(index, CheckIndexOption::IndexIsValid)
                   ? QVariant::fromValue(m_items.at(index.row()))
                   : QVariant();
    }
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override
    {
        return {{Qt::UserRole, "entry"}};
    }

    [[nodiscard]] const QList<Item> &items() const
    {
        return m_items;
    }

    // Every id has to be there only once.
    void setItems(const QList<Item> &next)
    {
        for (int row = rowCount() - 1; row >= 0; --row) {
            if (!std::ranges::contains(next, m_items.at(row).id, &Item::id)) {
                beginRemoveRows({}, row, row);
                m_items.removeAt(row);
                endRemoveRows();
            }
        }
        for (int row = 0; row < next.size(); ++row) {
            const Item &item = next.at(row);
            const auto known = std::find_if(m_items.cbegin() + row, m_items.cend(),
                                            [&item](const Item &other) { return other.id == item.id; });
            if (known == m_items.cend()) {
                beginInsertRows({}, row, row);
                m_items.insert(row, item);
                endInsertRows();
                continue;
            }
            const int from = static_cast<int>(std::distance(m_items.cbegin(), known));
            if (from != row) {
                beginMoveRows({}, from, from, {}, row);
                m_items.move(from, row);
                endMoveRows();
            }
            if (m_items.at(row) != item) {
                m_items[row] = item;
                Q_EMIT dataChanged(index(row), index(row));
            }
        }
    }

private:
    QList<Item> m_items;
};
} // namespace Orla
