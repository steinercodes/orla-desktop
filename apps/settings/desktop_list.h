#pragma once

#include <QDBusServiceWatcher>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

class QDBusPendingCallWatcher;

namespace Orla
{
// The virtual desktops, from the shell: only the shell may ask the compositor for them (src/shell/shell_commands.h).
class DesktopList : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Desks)
    QML_SINGLETON
    // Whether the shell answers.
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // Whether the compositor can arrange windows now.
    Q_PROPERTY(bool arranges READ arranges NOTIFY changed)
    // In their order, each with "id", "name", "windows" and "current".
    Q_PROPERTY(QVariantList list READ list NOTIFY changed)

public:
    explicit DesktopList(QObject *parent = nullptr);

    [[nodiscard]] bool isAvailable() const
    {
        return m_available;
    }
    [[nodiscard]] bool arranges() const
    {
        return m_arranges;
    }
    [[nodiscard]] QVariantList list() const
    {
        return m_list;
    }

    // Asks again, to notice a shell that no longer answers.
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void add();
    Q_INVOKABLE void rename(const QString &id, const QString &name);
    Q_INVOKABLE void move(const QString &id, int step);
    Q_INVOKABLE void remove(const QString &id);
    // All windows of the current one: "grid", "columns" or "cascade".
    Q_INVOKABLE void arrange(const QString &kind);
    Q_INVOKABLE void showOverview();
    // Ends the session. The shell closes the windows first.
    Q_INVOKABLE void leaveSession();

Q_SIGNALS:
    void changed();
    // The shell did not answer to a request.
    void refused();

private:
    void ask(const QString &method, const QVariantList &arguments);
    void answered(QDBusPendingCallWatcher *watcher);
    void take(const QString &state);
    void setAvailable(bool available);

    QDBusServiceWatcher m_watcher;
    QTimer m_retry;
    QVariantList m_list;
    bool m_available = true; // Until something says the contrary.
    bool m_arranges = true;
    bool m_asking = false;
    bool m_askAgain = false;
};
} // namespace Orla
