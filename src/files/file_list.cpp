#include "file_list.h"

#include "app_search.h"

#include <QDir>
#include <QFutureWatcher>
#include <QSet>
#include <QtConcurrentRun>

#include <algorithm>
#include <chrono>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Orla
{
namespace
{
// More changes than this at once, and the list is made again instead of moving line by line.
constexpr qsizetype manyChanges = 64;
constexpr auto awaiting = 5s;
} // namespace

FileList::FileList(QObject *parent) : QAbstractListModel(parent), m_sorting(u"name"_s)
{
    m_collator.setNumericMode(true);
    m_collator.setCaseSensitivity(Qt::CaseInsensitive);
    m_patience.setSingleShot(true);
    m_patience.setInterval(awaiting);
    connect(&m_patience, &QTimer::timeout, this, [this] { m_awaited.clear(); });
    connect(this, &FileList::selectionChanged, this, &FileList::itemsChanged);
}

int FileList::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QHash<int, QByteArray> FileList::roleNames() const
{
    return {{Entry, "entry"}, {Selected, "selected"}, {Current, "current"}, {Items, "items"}};
}

QVariant FileList::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const FileEntry &entry = m_rows.at(index.row()).entry;
    switch (role) {
    case Qt::DisplayRole:
        return entry.name;
    case Entry:
        return QVariant::fromValue(entry);
    case Selected:
        return m_selected.contains(entry.url);
    case Current:
        return entry.url == m_last;
    case Items:
        if (!entry.isFolder() || !entry.url.isLocalFile()) {
            return -1;
        }
        if (m_items.value(entry.url).isOld) {
            countItems(entry.url);
        }
        return m_items.value(entry.url).items;
    default:
        return {};
    }
}

// Away from the interface, because a folder may be of a slow disc.
void FileList::countItems(const QUrl &folder) const
{
    Count &one = m_items[folder];
    one.isOld = false;
    one.asked = ++m_asked;
    auto *self = const_cast<FileList *>(this); // NOLINT(cppcoreguidelines-pro-type-const-cast)
    // Its answer always comes later. That of QFuture::then() would come at once when the folder was already counted,
    // and with that the list would change while somebody reads it.
    auto *watcher = new QFutureWatcher<int>(self);
    connect(watcher, &QFutureWatcher<int>::finished, self, [self, watcher, folder, asked = m_asked] {
        const int items = watcher->result();
        watcher->deleteLater();
        const auto known = self->m_items.find(folder);
        if (known == self->m_items.end() || known->asked != asked || known->items == items) {
            return;
        }
        known->items = items;
        const int row = self->rowOf(folder);
        if (row >= 0) {
            const QModelIndex place = self->index(row);
            Q_EMIT self->dataChanged(place, place, {Items});
            Q_EMIT self->itemsChanged();
        }
    });
    watcher->setFuture(QtConcurrent::run([path = folder.toLocalFile(), hidden = m_showsHidden] {
        const QDir::Filters kinds = QDir::AllEntries | QDir::NoDotAndDotDot | QDir::System;
        return static_cast<int>(QDir(path).entryList(hidden ? kinds | QDir::Hidden : kinds).size());
    }));
}

void FileList::countAgain(int row)
{
    const auto known = row < 0 ? m_items.end() : m_items.find(m_rows.at(row).entry.url);
    if (known != m_items.end()) {
        known->isOld = true;
        Q_EMIT dataChanged(index(row), index(row), {Items});
        Q_EMIT itemsChanged();
    }
}

bool FileList::isShown(const FileEntry &entry) const
{
    return (m_showsHidden || !entry.hidden) && (entry.isFolder() || (!m_onlyFolders && m_filter.takes(entry.name)));
}

FileList::Row FileList::rowFor(const FileEntry &entry) const
{
    return {.entry = entry, .key = m_collator.sortKey(entry.name)};
}

bool FileList::isBefore(const Row &one, const Row &other) const
{
    if (one.entry.isFolder() != other.entry.isFolder()) {
        return one.entry.isFolder();
    }
    if (m_sorting == "date"_L1 && one.entry.modified != other.entry.modified) {
        return one.entry.modified > other.entry.modified;
    }
    if (m_sorting == "size"_L1 && one.entry.size != other.entry.size) {
        return one.entry.size > other.entry.size;
    }
    if (m_sorting == "type"_L1 && one.entry.typeName != other.entry.typeName) {
        return one.entry.typeName.localeAwareCompare(other.entry.typeName) < 0;
    }
    const int order = one.key.compare(other.key);
    // Two that only differ in case or accents still have an order of their own.
    return order != 0 ? order < 0 : one.entry.url < other.entry.url;
}

void FileList::rebuild()
{
    beginResetModel();
    m_rows.clear();
    for (const FileEntry &entry : std::as_const(m_all)) {
        if (isShown(entry)) {
            m_rows.append(rowFor(entry));
        }
    }
    std::ranges::sort(m_rows, [this](const Row &one, const Row &other) { return isBefore(one, other); });
    m_places.clear();
    remember(0);
    endResetModel();
    Q_EMIT countChanged();
}

void FileList::remember(int from)
{
    for (int row = from; row < count(); ++row) {
        m_places.insert(m_rows.at(row).entry.url, row);
    }
}

void FileList::insert(const FileEntry &entry)
{
    const Row added = rowFor(entry);
    const auto place = std::ranges::lower_bound(
        m_rows, added, [this](const Row &one, const Row &other) { return isBefore(one, other); });
    const int row = static_cast<int>(std::distance(m_rows.begin(), place));
    beginInsertRows({}, row, row);
    m_rows.insert(row, added);
    remember(row);
    endInsertRows();
}

void FileList::take(int row)
{
    beginRemoveRows({}, row, row);
    m_places.remove(m_rows.takeAt(row).entry.url);
    remember(row);
    endRemoveRows();
}

void FileList::put(const QList<FileEntry> &entries)
{
    if (entries.isEmpty()) {
        return;
    }
    if (m_isHeld) {
        m_changes.append({.here = entries});
        return;
    }
    const bool isMuch = entries.size() > manyChanges;
    for (const FileEntry &entry : entries) {
        const auto known = m_all.constFind(entry.url);
        const bool isNew = known == m_all.constEnd();
        if (!isNew && *known == entry) {
            // Its inside may be what changed.
            countAgain(rowOf(entry.url));
            continue;
        }
        m_all.insert(entry.url, entry);
        if (const auto counted = m_items.find(entry.url); counted != m_items.end()) {
            counted->isOld = true;
        }
        if (isMuch) {
            continue;
        }
        const int row = rowOf(entry.url);
        if (row >= 0) {
            const Row changed = rowFor(entry);
            const bool stays = isShown(entry) && (row == 0 || isBefore(m_rows.at(row - 1), changed)) &&
                               (row + 1 == count() || isBefore(changed, m_rows.at(row + 1)));
            if (stays) {
                m_rows[row] = changed;
                const QModelIndex place = index(row);
                Q_EMIT dataChanged(place, place);
                continue;
            }
            take(row);
        }
        if (isShown(entry)) {
            insert(entry);
        }
    }
    if (isMuch) {
        rebuild();
    } else {
        Q_EMIT countChanged();
    }
    lookForAwaited();
    if (!m_selected.isEmpty()) {
        Q_EMIT selectionChanged(); // The facts of one of them may be others.
    }
}

void FileList::remove(const QList<QUrl> &urls)
{
    if (m_isHeld) {
        m_changes.append({.gone = urls});
        return;
    }
    const bool isMuch = urls.size() > manyChanges;
    bool wasSelected = false;
    for (const QUrl &url : urls) {
        if (m_all.remove(url) == 0) {
            continue;
        }
        m_items.remove(url);
        wasSelected = m_selected.remove(url) || wasSelected;
        if (url == m_last || url == m_first) {
            // The keyboard goes on from the same place.
            const int row = rowOf(url);
            const FileEntry next = entry(row + 1).url.isEmpty() ? entry(row - 1) : entry(row + 1);
            (url == m_last ? m_last : m_first) = next.url;
        }
        if (const int row = rowOf(url); row >= 0 && !isMuch) {
            take(row);
        }
    }
    if (isMuch) {
        rebuild();
    } else {
        Q_EMIT countChanged();
    }
    if (wasSelected) {
        tellSelection();
    }
}

void FileList::clearEntries()
{
    m_changes.clear();
    m_all.clear();
    m_items.clear();
    m_selected.clear();
    m_first.clear();
    m_last.clear();
    rebuild();
    Q_EMIT selectionChanged();
}

void FileList::setHeld(bool held)
{
    if (m_isHeld == held) {
        return;
    }
    m_isHeld = held;
    const QList<Change> changes = std::exchange(m_changes, {});
    for (const Change &change : changes) {
        change.gone.isEmpty() ? put(change.here) : remove(change.gone);
    }
    Q_EMIT heldChanged();
}

void FileList::setLoading(bool loading)
{
    if (m_isLoading != loading) {
        m_isLoading = loading;
        Q_EMIT loadingChanged();
    }
}

void FileList::setSorting(const QString &sorting)
{
    if (m_sorting == sorting || !QStringList{u"name"_s, u"type"_s, u"date"_s, u"size"_s}.contains(sorting)) {
        return;
    }
    m_sorting = sorting;
    rebuild();
    Q_EMIT sortingChanged();
}

void FileList::setShowsHidden(bool shows)
{
    if (m_showsHidden == shows) {
        return;
    }
    m_showsHidden = shows;
    m_items.clear();
    show();
    Q_EMIT showsHiddenChanged();
}

void FileList::setFilter(const FileFilter &filter)
{
    if (filter != m_filter) {
        m_filter = filter;
        show();
        Q_EMIT filterChanged();
    }
}

void FileList::setOnlyFolders(bool only)
{
    if (only != m_onlyFolders) {
        m_onlyFolders = only;
        show();
        Q_EMIT filterChanged();
    }
}

void FileList::show()
{
    m_selected.removeIf([this](const QUrl &url) { return !isShown(m_all.value(url)); });
    rebuild();
    Q_EMIT selectionChanged();
}

int FileList::itemsIn(int row) const
{
    return data(index(row), Items).toInt();
}

int FileList::selectedItems() const
{
    return m_selected.size() == 1 ? itemsIn(rowOf(*m_selected.cbegin())) : -1;
}

FileEntry FileList::entry(int row) const
{
    return row >= 0 && row < count() ? m_rows.at(row).entry : FileEntry();
}

int FileList::rowOf(const QUrl &url) const
{
    return m_places.value(url, -1);
}

bool FileList::isSelected(int row) const
{
    return m_selected.contains(entry(row).url);
}

int FileList::current() const
{
    return rowOf(m_last);
}

QList<FileEntry> FileList::selectedEntries() const
{
    QList<FileEntry> result;
    for (const Row &row : m_rows) {
        if (m_selected.contains(row.entry.url)) {
            result.append(row.entry);
        }
    }
    return result;
}

QList<QUrl> FileList::selected() const
{
    QList<QUrl> result;
    for (const Row &row : m_rows) {
        if (m_selected.contains(row.entry.url)) {
            result.append(row.entry.url);
        }
    }
    return result;
}

int FileList::find(const QString &beginning, int after) const
{
    const QString wanted = folded(beginning);
    for (int step = 1; step <= count() && !wanted.isEmpty(); ++step) {
        const int row = (qMax(after, -1) + step) % count();
        if (folded(m_rows.at(row).entry.name).startsWith(wanted)) {
            return row;
        }
    }
    return -1;
}

void FileList::tellSelection()
{
    const auto isFolder = [this](const QUrl &url) { return m_all.value(url).isFolder(); };
    if (m_foldersAlone && !std::ranges::all_of(m_selected, isFolder)) {
        m_selected.removeIf(isFolder);
    }
    if (count() > 0) {
        Q_EMIT dataChanged(index(0), index(count() - 1), {Selected, Current});
    }
    Q_EMIT selectionChanged();
}

void FileList::select(int row, Way way)
{
    const QUrl url = entry(row).url;
    if (url.isEmpty()) {
        return;
    }
    const int first = rowOf(m_first);
    if (way == Extend && first >= 0) {
        m_selected.clear();
        for (int one = qMin(first, row); one <= qMax(first, row); ++one) {
            m_selected.insert(m_rows.at(one).entry.url);
        }
    } else {
        if (way == Only) {
            m_selected.clear();
        }
        if (!m_selected.remove(url)) {
            m_selected.insert(url);
        }
        m_first = url;
    }
    m_last = url;
    tellSelection();
}

void FileList::moveTo(int row)
{
    if (const QUrl url = entry(row).url; !url.isEmpty() && url != m_last) {
        m_last = url;
        tellSelection();
    }
}

void FileList::selectAll()
{
    for (const Row &row : std::as_const(m_rows)) {
        m_selected.insert(row.entry.url);
    }
    tellSelection();
}

void FileList::selectRows(const QList<int> &rows, const QList<QUrl> &with)
{
    QSet<QUrl> next;
    for (const QUrl &url : with) {
        if (m_places.contains(url)) {
            next.insert(url);
        }
    }
    for (const int row : rows) {
        if (const QUrl url = entry(row).url; !url.isEmpty()) {
            next.insert(url);
        }
    }
    if (next == m_selected) {
        return;
    }
    m_selected = std::move(next);
    m_first = m_last = entry(rows.value(0, -1)).url;
    tellSelection();
}

void FileList::clearSelection()
{
    if (m_selected.isEmpty()) {
        return;
    }
    m_selected.clear();
    tellSelection();
}

void FileList::recount()
{
    for (Count &one : m_items) {
        one.isOld = true;
    }
    if (count() > 0) {
        Q_EMIT dataChanged(index(0), index(count() - 1), {Items});
        Q_EMIT itemsChanged();
    }
}

void FileList::replace(const QList<FileEntry> &entries)
{
    QSet<QUrl> still;
    for (const FileEntry &entry : entries) {
        still.insert(entry.url);
    }
    QList<QUrl> gone = m_all.keys();
    gone.removeIf([&still](const QUrl &url) { return still.contains(url); });
    remove(gone);
    put(entries);
}

void FileList::await(const QList<QUrl> &urls)
{
    m_awaited = QSet<QUrl>(urls.cbegin(), urls.cend());
    m_patience.start();
    lookForAwaited();
}

void FileList::lookForAwaited()
{
    if (m_awaited.isEmpty() ||
        !std::ranges::all_of(m_awaited, [this](const QUrl &url) { return m_places.contains(url); })) {
        return;
    }
    const QSet<QUrl> here = std::exchange(m_awaited, {});
    m_patience.stop();
    m_selected = here;
    int row = count();
    for (const QUrl &url : here) {
        row = qMin(row, rowOf(url));
    }
    m_first = m_last = entry(row).url;
    tellSelection();
    Q_EMIT arrived(row);
}
} // namespace Orla
