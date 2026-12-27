#include "file_layout.h"

#include <algorithm>
#include <cmath>

namespace Orla
{
FileLayout::FileLayout(QObject *parent) : QObject(parent)
{
    // Many things change together, when the window opens or gets another size.
    m_soon.setSingleShot(true);
    m_soon.setInterval(0);
    connect(&m_soon, &QTimer::timeout, this, &FileLayout::layOut);
}

void FileLayout::setList(FileList *list)
{
    if (list == m_list) {
        return;
    }
    if (m_list) {
        m_list->disconnect(this);
    }
    m_list = list;
    if (m_list) {
        // At once: a row that is gone has no place.
        connect(m_list, &QAbstractItemModel::modelReset, this, &FileLayout::layOut);
        connect(m_list, &QAbstractItemModel::rowsInserted, this, &FileLayout::layOut);
        connect(m_list, &QAbstractItemModel::rowsRemoved, this, &FileLayout::layOut);
        connect(m_list, &QAbstractItemModel::dataChanged, this,
                [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                    if (roles.isEmpty()) {
                        layOut(); // A name may be another one.
                    } else {
                        ++m_version;
                        Q_EMIT laidOut();
                    }
                });
    }
    Q_EMIT listChanged();
    layOut();
}

template <typename Value>
void FileLayout::change(Value FileLayout::*member, const Value &value)
{
    if (this->*member == value) {
        return;
    }
    this->*member = value;
    Q_EMIT asked();
    m_soon.start();
}

void FileLayout::setWidth(qreal width)
{
    if (m_width == width) {
        return;
    }
    // Not later: the items would jump while the window gets another size.
    m_width = width;
    Q_EMIT asked();
    layOut();
}
void FileLayout::setGrid(bool grid)
{
    if (m_isGrid != grid) {
        m_isGrid = grid;
        Q_EMIT asked();
        layOut();
    }
}
void FileLayout::setFont(const QFont &font)
{
    if (m_names.setFont(font)) {
        Q_EMIT asked();
        m_soon.start();
    }
}
void FileLayout::setFontSize(qreal size)
{
    if (m_names.setSize(size)) {
        Q_EMIT asked();
        m_soon.start();
    }
}
void FileLayout::setNameLine(qreal height)
{
    change(&FileLayout::m_nameLine, height);
}
void FileLayout::setNamePadding(qreal padding)
{
    change(&FileLayout::m_namePadding, padding);
}
void FileLayout::setMinimumTile(int width)
{
    change(&FileLayout::m_minimumTile, width);
}
void FileLayout::setGap(int gap)
{
    change(&FileLayout::m_gap, gap);
}
void FileLayout::setTileHeight(int height)
{
    change(&FileLayout::m_tileHeight, height);
}
void FileLayout::setRowHeight(int height)
{
    change(&FileLayout::m_rowHeight, height);
}

void FileLayout::layOut()
{
    m_soon.stop();
    const int count = m_list ? m_list->count() : 0;
    m_columns = m_isGrid ? std::max(1, static_cast<int>((m_width + m_gap) / (m_minimumTile + m_gap))) : 1;
    const int all = (count + m_columns - 1) / m_columns;
    m_tops.clear();
    m_tops.reserve(all + 1);
    m_tops.append(0);
    const qreal room = (m_width + m_gap) / m_columns - m_gap - 2 * m_namePadding;
    qreal top = 0;
    for (int line = 0; line < all; ++line) {
        if (!m_isGrid) {
            top += m_rowHeight;
        } else {
            bool isLong = false;
            for (int row = line * m_columns; row < std::min(count, (line + 1) * m_columns) && !isLong; ++row) {
                isLong = m_names.of(m_list->entry(row).name) > room;
            }
            top += m_tileHeight + (isLong ? 2 : 1) * m_nameLine + m_gap;
        }
        m_tops.append(top);
    }
    ++m_version;
    Q_EMIT laidOut();
}

int FileLayout::lines() const
{
    return static_cast<int>(m_tops.size()) - 1;
}

int FileLayout::lineAt(qreal y) const
{
    const auto after = std::ranges::upper_bound(m_tops, y);
    return std::clamp(static_cast<int>(std::distance(m_tops.begin(), after)) - 1, 0, std::max(0, lines() - 1));
}

QRectF FileLayout::place(int row) const
{
    const int line = row / m_columns;
    if (!m_list || row < 0 || row >= m_list->count() || line >= lines()) {
        return {};
    }
    const qreal top = std::round(m_tops.at(line));
    const qreal bottom = std::round(m_tops.at(line + 1) - (m_isGrid ? m_gap : 0));
    if (!m_isGrid) {
        return {0, top, m_width, bottom - top};
    }
    const qreal step = (m_width + m_gap) / m_columns;
    const qreal left = std::round(row % m_columns * step);
    return {left, top, std::round((row % m_columns + 1) * step - m_gap) - left, bottom - top};
}

int FileLayout::firstAt(qreal top) const
{
    return lineAt(top) * m_columns;
}

int FileLayout::endAt(qreal bottom) const
{
    const int count = m_list ? m_list->count() : 0;
    return bottom <= 0 ? 0 : std::min(count, (lineAt(bottom) + 1) * m_columns);
}

QList<int> FileLayout::rowsIn(const QRectF &area) const
{
    QList<int> result;
    for (int row = firstAt(area.top()); row < endAt(area.bottom()); ++row) {
        if (place(row).intersects(area)) {
            result.append(row);
        }
    }
    return result;
}

int FileLayout::step(int row, int key, qreal page) const
{
    const int count = m_list ? m_list->count() : 0;
    if (count == 0) {
        return -1;
    }
    if (row < 0) {
        return key == Qt::Key_End ? count - 1 : 0;
    }
    int next = row;
    switch (key) {
    case Qt::Key_Left:
        next = m_isGrid ? row - 1 : row;
        break;
    case Qt::Key_Right:
        next = m_isGrid ? row + 1 : row;
        break;
    case Qt::Key_Up:
        next = row < m_columns ? row : row - m_columns;
        break;
    case Qt::Key_Down:
        // From the line before the last, which may be shorter, to its end.
        next = row / m_columns == (count - 1) / m_columns ? row : row + m_columns;
        break;
    case Qt::Key_Home:
        next = 0;
        break;
    case Qt::Key_End:
        next = count - 1;
        break;
    case Qt::Key_PageUp:
    case Qt::Key_PageDown: {
        const QRectF here = place(row);
        const qreal there = here.top() + (key == Qt::Key_PageDown ? page : -page);
        next = std::max(0, lineAt(there)) * m_columns + row % m_columns;
        break;
    }
    default:
        break;
    }
    return std::clamp(next, 0, count - 1);
}
} // namespace Orla
