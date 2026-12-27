#include "output_model.h"

#include <algorithm>
#include <utility>

namespace Orla
{
int OutputModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_outputs.size());
}

QVariant OutputModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const Output &output = m_outputs.at(index.row());
    switch (role) {
    case Name:
        return output.name;
    case Geometry:
        return output.geometry;
    case Primary:
        return output.name == primary();
    default:
        return {};
    }
}

QHash<int, QByteArray> OutputModel::roleNames() const
{
    return {{Name, "name"}, {Geometry, "geometry"}, {Primary, "primary"}};
}

void OutputModel::setOutputs(const QList<Output> &outputs)
{
    for (int row = rowCount() - 1; row >= 0; --row) {
        if (!std::ranges::contains(outputs, m_outputs.at(row).name, &Output::name)) {
            beginRemoveRows({}, row, row);
            m_outputs.removeAt(row);
            endRemoveRows();
        }
    }
    for (const Output &output : outputs) {
        if (output.name.isEmpty()) {
            continue; // Qt keeps one like this while there is no monitor.
        }
        const auto known = std::ranges::find(m_outputs, output.name, &Output::name);
        if (known == m_outputs.end()) {
            beginInsertRows({}, rowCount(), rowCount());
            m_outputs.append(output);
            endInsertRows();
        } else {
            *known = output;
        }
    }
    if (rowCount() > 0) {
        Q_EMIT dataChanged(index(0), index(rowCount() - 1), {Geometry, Primary});
    }
}

Output OutputModel::at(const QPoint &point) const
{
    const auto found =
        std::ranges::find_if(m_outputs, [&point](const Output &output) { return output.geometry.contains(point); });
    return found == m_outputs.end() ? Output() : *found;
}

Output OutputModel::of(const QRect &area) const
{
    // A window outside of all monitors has no part to compare, so the distance decides.
    const auto rank = [&area](const Output &output) {
        const QRect shown = output.geometry & area;
        return std::pair(-qint64(shown.width()) * shown.height(),
                         (output.geometry.center() - area.center()).manhattanLength());
    };
    const auto best = std::ranges::min_element(m_outputs, {}, rank);
    return best == m_outputs.end() ? Output() : *best;
}

void OutputModel::setPrimary(const QString &name)
{
    if (name == m_primary) {
        return;
    }
    m_primary = name;
    if (rowCount() > 0) {
        Q_EMIT dataChanged(index(0), index(rowCount() - 1), {Primary});
    }
}

QString OutputModel::primary() const
{
    return m_outputs.isEmpty() || std::ranges::contains(m_outputs, m_primary, &Output::name)
               ? m_primary
               : m_outputs.constFirst().name;
}
} // namespace Orla
