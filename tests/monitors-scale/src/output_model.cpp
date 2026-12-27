#include "output_model.h"

namespace orla::proof {

int OutputModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_names.size());
}

QVariant OutputModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const QString &name = m_names.at(index.row());
    switch (role) {
    case NameRole:
        return name;
    case PrimaryRole:
        return name == m_primary;
    default:
        return {};
    }
}

QHash<int, QByteArray> OutputModel::roleNames() const
{
    return {{NameRole, "name"}, {PrimaryRole, "primary"}};
}

void OutputModel::setOutputs(const QStringList &names)
{
    for (int row = rowCount() - 1; row >= 0; --row) {
        if (!names.contains(m_names.at(row))) {
            beginRemoveRows({}, row, row);
            m_names.removeAt(row);
            endRemoveRows();
        }
    }
    for (const QString &name : names) {
        if (!name.isEmpty() && !m_names.contains(name)) {
            beginInsertRows({}, rowCount(), rowCount());
            m_names.append(name);
            endInsertRows();
        }
    }
}

void OutputModel::setPrimary(const QString &name)
{
    if (name == m_primary) {
        return;
    }
    m_primary = name;
    if (rowCount() > 0) {
        Q_EMIT dataChanged(index(0), index(rowCount() - 1), {PrimaryRole});
    }
}

} // namespace orla::proof
