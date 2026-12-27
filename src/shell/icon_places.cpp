#include "icon_places.h"

#include "places.h"
#include "stored_values.h"

#include <KConfigGroup>

#include <QCollator>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <numeric>
#include <ranges>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Orla
{
namespace
{
// Where a file that comes from another place is held: a little under its middle, as in the prototype.
constexpr QPointF held(.5, .4);
// Of the files that are not there any more, so that one that comes back finds its place.
constexpr qsizetype mostForgotten = 200;

// A key that begins with "#" would be read as a comment. No name of a file has this in it.
constexpr QChar beforeName = u'/';

KConfigGroup placesIn(const KSharedConfig::Ptr &store)
{
    return store->group(u"Places"_s);
}
} // namespace

IconPlaces::IconPlaces(QObject *parent)
    : IconPlaces(usesDefaultPreferences()
                     ? KSharedConfig::openConfig(QString(), KConfig::SimpleConfig) // Only in memory.
                     : KSharedConfig::openStateConfig(u"orla-iconsstaterc"_s),
                 parent)
{
}

IconPlaces::IconPlaces(const KSharedConfig::Ptr &store, QObject *parent) : QObject(parent), m_store(store)
{
    // Many things change together, when the screen or the size of the icons is another one.
    m_soon.setSingleShot(true);
    m_soon.setInterval(0);
    connect(&m_soon, &QTimer::timeout, this, &IconPlaces::layOut);
    m_storing.setSingleShot(true);
    m_storing.setInterval(300ms);
    connect(&m_storing, &QTimer::timeout, this, &IconPlaces::store);
    read();
}

IconPlaces::~IconPlaces()
{
    if (m_storing.isActive()) {
        store();
    }
}

void IconPlaces::read()
{
    const KConfigGroup group = placesIn(m_store);
    const QStringList keys = group.keyList();
    for (const QString &key : keys) {
        const QStringList numbers = group.readEntry(key, QString()).split(u' ');
        bool isX = false;
        bool isY = false;
        const double x = numbers.value(0).toDouble(&isX);
        const double y = numbers.value(1).toDouble(&isY);
        const bool isPlace = isX && isY && std::isfinite(x) && std::isfinite(y) && x >= 0 && y >= 0;
        if (isPlace && key.startsWith(beforeName)) {
            m_own.insert(key.sliced(1), {x, y});
        }
    }
}

void IconPlaces::own(const QString &name, const QPointF &cell)
{
    const auto place = m_own.constFind(name);
    if (place != m_own.constEnd() && *place == cell) {
        return;
    }
    m_own.insert(name, cell);
    // At once: another monitor may be the primary one before this is on the disc, and it reads them from here.
    placesIn(m_store).writeEntry(beforeName + name, u"%1 %2"_s.arg(cell.x(), 0, 'g', 6).arg(cell.y(), 0, 'g', 6));
    m_storing.start();
}

void IconPlaces::store()
{
    m_storing.stop();
    // Of a folder that nobody can read now, everything would be forgotten.
    if (m_list && !m_list->isLoading() && m_own.size() - m_list->count() > mostForgotten) {
        QSet<QString> here;
        for (int row = 0; row < m_list->count(); ++row) {
            here.insert(m_list->entry(row).url.fileName());
        }
        m_own.removeIf([&here](const auto &place) { return !here.contains(place.key()); });
    }
    KConfigGroup group = placesIn(m_store);
    const QStringList keys = group.keyList();
    for (const QString &key : keys) {
        if (!key.startsWith(beforeName) || !m_own.contains(key.sliced(1))) {
            group.deleteEntry(key);
        }
    }
    m_store->syncNow();
}

void IconPlaces::setList(FileList *list)
{
    if (list == m_list) {
        return;
    }
    if (m_list) {
        m_list->disconnect(this);
    }
    m_list = list;
    if (m_list) {
        // One that comes or goes is no reason for the others to move.
        connect(m_list, &QAbstractItemModel::rowsAboutToBeInserted, this, &IconPlaces::keepSeen);
        connect(m_list, &QAbstractItemModel::rowsAboutToBeRemoved, this, &IconPlaces::keepSeen);
        // At once: a row that is gone has no place.
        connect(m_list, &QAbstractItemModel::modelReset, this, &IconPlaces::layOut);
        connect(m_list, &QAbstractItemModel::rowsInserted, this, [this](const QModelIndex &, int first, int last) {
            arrive(first, last);
            layOut();
        });
        connect(m_list, &QAbstractItemModel::rowsRemoved, this, &IconPlaces::layOut);
        connect(m_list, &FileList::renamed, this, &IconPlaces::rename);
        connect(m_list, &QAbstractItemModel::dataChanged, this,
                [this](const QModelIndex &, const QModelIndex &, const QList<int> &roles) {
                    // A name may be another one.
                    if (roles.isEmpty() || roles.contains(FileList::Entry)) {
                        layOut();
                    }
                });
    }
    Q_EMIT listChanged();
    layOut();
}

void IconPlaces::setFont(const QFont &font)
{
    if (m_names.setFont(font)) {
        Q_EMIT asked();
        m_soon.start();
    }
}

void IconPlaces::setFontSize(qreal size)
{
    if (m_names.setSize(size)) {
        Q_EMIT asked();
        m_soon.start();
    }
}

IconPlaces::Cell IconPlaces::cellOf(const QPointF &place) const
{
    return {static_cast<int>(std::floor(place.x() + .5)), static_cast<int>(std::floor(place.y() + .5))};
}

QPointF IconPlaces::inside(const QPointF &place) const
{
    return {std::clamp(place.x(), 0., m_columns - 1.), std::clamp(place.y(), 0., m_rows - 1.)};
}

void IconPlaces::layOut()
{
    m_soon.stop();
    const int count = m_list ? m_list->count() : 0;
    m_cells.assign(count, nowhere);
    QSet<Cell> taken;
    const bool isFull = count > m_columns * m_rows;
    if (isFull) {
        taken.insert({m_columns - 1, m_rows - 1}); // It tells about the rest.
    }
    QList<int> free;
    for (int row = 0; row < count; ++row) {
        const auto own = m_own.constFind(m_list->entry(row).url.fileName());
        if (own == m_own.constEnd()) {
            free.append(row);
            continue;
        }
        const QPointF place = inside(*own);
        const Cell cell = cellOf(place);
        // Without the grid, they may cover one another.
        if (taken.contains(cell) && (m_isAligned || isFull)) {
            free.append(row);
            continue;
        }
        taken.insert(cell);
        m_cells[row] = m_isAligned ? QPointF(cell.first, cell.second) : place;
    }
    int next = 0;
    for (const int row : std::as_const(free)) {
        while (next < m_columns * m_rows && taken.contains({next / m_rows, next % m_rows})) {
            ++next;
        }
        if (next >= m_columns * m_rows) {
            break;
        }
        m_cells[row] = QPointF(next / m_rows, next % m_rows); // NOLINT(bugprone-integer-division)
        ++next;
    }
    m_shown.clear();
    for (int row = 0; row < count; ++row) {
        if (hasPlace(row)) {
            m_shown.append(row);
        }
    }
    ++m_version;
    Q_EMIT laidOut();
}

int IconPlaces::left() const
{
    return static_cast<int>(m_cells.size() - m_shown.size());
}

QRectF IconPlaces::rest() const
{
    return left() == 0 ? QRectF()
                       : QRectF((m_columns - 1) * m_cell.width(), (m_rows - 1) * m_cell.height(),
                                m_cell.width() - m_gap, m_iconHeight + 2 * m_nameLine);
}

QRectF IconPlaces::place(int row) const
{
    // The list may be ahead of this for a moment.
    if (!m_list || row >= m_list->count() || !hasPlace(row)) {
        return {};
    }
    const QPointF cell = m_cells.at(row);
    const bool isLong = m_names.of(m_list->entry(row).name) > m_nameWidth;
    return {std::round(cell.x() * m_cell.width()), std::round(cell.y() * m_cell.height()),
            static_cast<qreal>(m_cell.width() - m_gap), m_iconHeight + (isLong ? 2 : 1) * m_nameLine};
}

QList<int> IconPlaces::rowsIn(const QRectF &area) const
{
    QList<int> result;
    // Where two cover one another, the last one is over the other.
    for (const int row : m_shown | std::views::reverse) {
        if (place(row).intersects(area)) {
            result.append(row);
        }
    }
    return result;
}

int IconPlaces::step(int row, int key, qreal) const
{
    if (m_shown.isEmpty()) {
        return -1;
    }
    const auto byColumn = [this](int one, int other) {
        const QPointF &first = m_cells.at(one);
        const QPointF &second = m_cells.at(other);
        return std::pair(first.x(), first.y()) < std::pair(second.x(), second.y());
    };
    if (key == Qt::Key_End) {
        return *std::ranges::max_element(m_shown, byColumn);
    }
    if (key == Qt::Key_Home || !hasPlace(row)) {
        return *std::ranges::min_element(m_shown, byColumn);
    }
    QPointF way;
    switch (key) {
    case Qt::Key_Left:
        way = {-1, 0};
        break;
    case Qt::Key_Right:
        way = {1, 0};
        break;
    case Qt::Key_Up:
    case Qt::Key_PageUp:
        way = {0, -1};
        break;
    default:
        way = {0, 1};
        break;
    }
    const QPointF here = m_cells.at(row);
    int best = row;
    double least = 0;
    for (const int other : m_shown) {
        const QPointF away = m_cells.at(other) - here;
        const double ahead = QPointF::dotProduct(away, way);
        if (ahead <= 0) {
            continue;
        }
        const double distance = ahead + std::abs((away.x() * way.y()) + (away.y() * way.x())) * 3;
        if (best == row || distance < least) {
            best = other;
            least = distance;
        }
    }
    return best;
}

QSet<IconPlaces::Cell> IconPlaces::takenBut(const QSet<QString> &names) const
{
    QSet<Cell> taken;
    for (const int row : m_shown) {
        if (row < m_list->count() && !names.contains(m_list->entry(row).url.fileName())) {
            taken.insert(cellOf(m_cells.at(row)));
        }
    }
    return taken;
}

void IconPlaces::put(const QString &name, QPointF cell, QSet<Cell> &taken)
{
    cell = inside(cell);
    if (m_isAligned) {
        const Cell wanted = cellOf(cell);
        std::optional<Cell> best;
        int least = 0;
        for (int column = 0; column < m_columns; ++column) {
            for (int row = 0; row < m_rows; ++row) {
                const int across = column - wanted.first;
                const int down = row - wanted.second;
                const int distance = (across * across) + (down * down);
                if ((!best || distance < least) && !taken.contains({column, row})) {
                    best = {column, row};
                    least = distance;
                }
            }
        }
        const Cell found = best.value_or(wanted);
        taken.insert(found);
        cell = QPointF(found.first, found.second);
    }
    own(name, cell);
}

void IconPlaces::keepAll()
{
    for (const int row : std::as_const(m_shown)) {
        if (row >= m_list->count()) {
            continue;
        }
        const QString name = m_list->entry(row).url.fileName();
        // One that is out of a screen that is smaller for now goes back when it is not any more.
        const auto place = m_own.constFind(name);
        if (place == m_own.constEnd() || inside(*place) == *place) {
            own(name, m_cells.at(row));
        }
    }
}

void IconPlaces::keepSeen()
{
    if (!m_list->isLoading() && !m_shown.isEmpty()) {
        keepAll();
    }
}

void IconPlaces::moveBy(const QList<QUrl> &files, const QPointF &distance)
{
    if (!m_list || m_cell.isEmpty()) {
        return;
    }
    const QPointF cells(distance.x() / m_cell.width(), distance.y() / m_cell.height());
    QSet<QString> names;
    QList<std::pair<QString, QPointF>> moved;
    for (const QUrl &file : files) {
        const int row = m_list->rowOf(file);
        if (hasPlace(row)) {
            names.insert(file.fileName());
            moved.append({file.fileName(), m_cells.at(row) + cells});
        }
    }
    QSet<Cell> taken = takenBut(names);
    keepAll();
    for (const auto &[name, cell] : std::as_const(moved)) {
        put(name, cell, taken);
    }
    layOut();
}

void IconPlaces::putAt(const QList<QUrl> &files, const QPointF &point)
{
    if (!m_list || m_cell.isEmpty() || files.isEmpty()) {
        return;
    }
    QSet<QString> names;
    for (const QUrl &file : files) {
        names.insert(file.fileName());
    }
    QSet<Cell> taken = takenBut(names);
    keepAll();
    QPointF cell(point.x() / m_cell.width() - held.x(), point.y() / m_cell.height() - held.y());
    for (const QUrl &file : files) {
        put(file.fileName(), cell, taken);
        cell.ry() += 1;
    }
    layOut();
}

void IconPlaces::expect(const QList<QUrl> &files, const QPointF &point)
{
    m_awaited.clear();
    m_arrived.clear();
    for (const QUrl &file : files) {
        m_awaited.insert(file.fileName());
    }
    m_awaitedPlace = point;
}

void IconPlaces::settle(const QList<QUrl> &files)
{
    if (!m_awaitedPlace) {
        return;
    }
    const QPointF place = *m_awaitedPlace;
    QList<QUrl> others;
    std::ranges::copy_if(files, std::back_inserter(others),
                         [this](const QUrl &file) { return !m_arrived.contains(file.fileName()); });
    const QPointF below(0, static_cast<qreal>(m_arrived.size()) * m_cell.height());
    putAt(others, place + below);
    m_awaited.clear();
    m_arrived.clear();
    m_awaitedPlace.reset();
}

void IconPlaces::arrive(int first, int last)
{
    if (!m_awaitedPlace || m_awaited.isEmpty()) {
        return;
    }
    const QPointF place = *m_awaitedPlace;
    QList<QUrl> files;
    for (int row = first; row <= last; ++row) {
        const QUrl file = m_list->entry(row).url;
        if (m_awaited.remove(file.fileName())) {
            files.append(file);
        }
    }
    if (files.isEmpty()) {
        return;
    }
    // Those that were already here first, because the rows are other ones now.
    layOut();
    const QPointF below(0, static_cast<qreal>(m_arrived.size()) * m_cell.height());
    putAt(files, place + below);
    for (const QUrl &file : std::as_const(files)) {
        m_arrived.insert(file.fileName());
    }
}

void IconPlaces::rename(const QUrl &from, const QUrl &to)
{
    // The others would go to another place, when this one is in another place of the order.
    keepAll();
    const auto place = m_own.constFind(from.fileName());
    if (place == m_own.constEnd() || from.fileName() == to.fileName()) {
        return;
    }
    const QPointF cell = *place;
    m_own.remove(from.fileName());
    placesIn(m_store).deleteEntry(beforeName + from.fileName());
    own(to.fileName(), cell);
}

void IconPlaces::arrange(const QString &by)
{
    if (!m_list) {
        return;
    }
    QList<int> rows(m_list->count());
    std::iota(rows.begin(), rows.end(), 0);
    QCollator collator;
    collator.setNumericMode(true);
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    // The folders first, as in every list of files.
    std::ranges::stable_sort(rows, [&](int one, int other) {
        const FileEntry first = m_list->entry(one);
        const FileEntry second = m_list->entry(other);
        if (first.isFolder() != second.isFolder()) {
            return first.isFolder();
        }
        const int types = by == "type"_L1 ? collator.compare(first.typeName, second.typeName) : 0;
        return types != 0 ? types < 0 : collator.compare(first.name, second.name) < 0;
    });
    m_own.clear();
    for (int place = 0; place < std::min<qsizetype>(rows.size(), qsizetype(m_columns) * m_rows); ++place) {
        own(m_list->entry(rows.at(place)).url.fileName(),
            QPointF(place / m_rows, place % m_rows)); // NOLINT(bugprone-integer-division)
    }
    layOut();
}
} // namespace Orla
