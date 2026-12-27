#include "window_list_model.h"

#include <algorithm>
#include <iterator>
#include <utility>

namespace orla::proof {

WindowListModel::WindowListModel(WindowSource &source, AppIdentity identity, QObject *parent)
    : QAbstractListModel(parent)
    , m_source(source)
    , m_identity(std::move(identity))
{
    connect(&m_source, &WindowSource::windowAdded, this, &WindowListModel::upsert);
    connect(&m_source, &WindowSource::windowChanged, this, &WindowListModel::upsert);
    connect(&m_source, &WindowSource::windowRemoved, this, &WindowListModel::remove);
    const QList<WindowInfo> current = m_source.windows();
    for (const WindowInfo &window : current) {
        upsert(window);
    }
}

int WindowListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(m_windows.size());
}

QVariant WindowListModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid | CheckIndexOption::ParentIsInvalid)) {
        return {};
    }
    const WindowInfo &window = m_windows.at(index.row());
    switch (role) {
    case IdRole:
        return window.id;
    case AppIdRole:
        return window.appId;
    case TitleRole:
        return window.title;
    case DesktopEntryRole:
    case AppNameRole: {
        const auto entry = m_identity.resolve(window.appId);
        if (!entry) {
            return QString();
        }
        return role == AppNameRole ? entry->name : entry->id;
    }
    case ActiveRole:
        return window.active;
    case MinimizedRole:
        return window.minimized;
    case DesktopsRole:
        return window.desktops;
    default:
        return {};
    }
}

QHash<int, QByteArray> WindowListModel::roleNames() const
{
    return {
        {IdRole, "windowId"},         {AppIdRole, "appId"},     {TitleRole, "title"},
        {DesktopEntryRole, "desktopEntry"}, {AppNameRole, "appName"}, {ActiveRole, "active"},
        {MinimizedRole, "minimized"}, {DesktopsRole, "desktops"},
    };
}

bool WindowListModel::activate(const QString &id)
{
    return rowOf(id) >= 0 && m_source.activate(id);
}

bool WindowListModel::setMinimized(const QString &id, bool minimized)
{
    return rowOf(id) >= 0 && m_source.setMinimized(id, minimized);
}

bool WindowListModel::close(const QString &id)
{
    return rowOf(id) >= 0 && m_source.close(id);
}

bool WindowListModel::moveToDesktop(const QString &id, const QString &desktopId)
{
    return rowOf(id) >= 0 && m_source.moveToDesktop(id, desktopId);
}

void WindowListModel::upsert(const WindowInfo &window)
{
    const qsizetype row = rowOf(window.id);
    if (window.skipTaskbar) {
        remove(window.id);
        return;
    }
    if (row < 0) {
        const int end = static_cast<int>(m_windows.size());
        beginInsertRows({}, end, end);
        m_windows.append(window);
        endInsertRows();
        return;
    }
    if (m_windows.at(row) != window) {
        m_windows[row] = window;
        const QModelIndex changed = index(static_cast<int>(row));
        Q_EMIT dataChanged(changed, changed);
    }
}

void WindowListModel::remove(const QString &id)
{
    const qsizetype row = rowOf(id);
    if (row < 0) {
        return;
    }
    beginRemoveRows({}, static_cast<int>(row), static_cast<int>(row));
    m_windows.removeAt(row);
    endRemoveRows();
}

qsizetype WindowListModel::rowOf(const QString &id) const
{
    const auto found = std::find_if(m_windows.begin(), m_windows.end(),
                                    [&](const WindowInfo &window) { return window.id == id; });
    return found == m_windows.end() ? -1 : std::distance(m_windows.begin(), found);
}

} // namespace orla::proof
