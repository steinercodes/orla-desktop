#pragma once

#include "app_identity.h"
#include "window_source.h"

#include <QAbstractListModel>

namespace orla::proof {

// Windows a taskbar or dock may show: entries marked skipTaskbar, such as the shell's own
// layer surfaces, are left out.
class WindowListModel : public QAbstractListModel
{
    Q_OBJECT

public:
    enum Role {
        IdRole = Qt::UserRole + 1,
        AppIdRole,
        TitleRole,
        DesktopEntryRole,
        AppNameRole,
        ActiveRole,
        MinimizedRole,
        DesktopsRole,
    };
    Q_ENUM(Role)

    // The source must outlive the model.
    WindowListModel(WindowSource &source, AppIdentity identity, QObject *parent = nullptr);

    [[nodiscard]] int rowCount(const QModelIndex &parent = {}) const override;
    [[nodiscard]] QVariant data(const QModelIndex &index, int role) const override;
    [[nodiscard]] QHash<int, QByteArray> roleNames() const override;

    Q_INVOKABLE bool activate(const QString &id);
    Q_INVOKABLE bool setMinimized(const QString &id, bool minimized);
    Q_INVOKABLE bool close(const QString &id);
    Q_INVOKABLE bool moveToDesktop(const QString &id, const QString &desktopId);

private:
    void upsert(const WindowInfo &window);
    void remove(const QString &id);
    [[nodiscard]] qsizetype rowOf(const QString &id) const;

    WindowSource &m_source;
    AppIdentity m_identity;
    QList<WindowInfo> m_windows;
};

} // namespace orla::proof
