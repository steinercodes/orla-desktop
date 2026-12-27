#pragma once

#include <QList>
#include <QObject>
#include <QQuickWindow>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

#include <functional>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The program of an application of Orla runs only once. Opening it again brings its last window to the front, and gives
// it what the new request asked for.
class AppHost : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(App)
    QML_SINGLETON
    // Those of the program, without its name, from when it was opened the last time.
    Q_PROPERTY(QStringList arguments READ arguments NOTIFY requested)
    // What to do with them: one of the purposes of the application, or empty for the usual thing.
    Q_PROPERTY(QString purpose READ purpose NOTIFY requested)
    // The window that the person used last, which gets the requests.
    Q_PROPERTY(QQuickWindow *front READ front NOTIFY frontChanged)

public:
    static AppHost *create(QQmlEngine *, QJSEngine *);
    // The only one, which exists before the interface.
    [[nodiscard]] static AppHost &instance();

    [[nodiscard]] QStringList arguments() const
    {
        return m_arguments;
    }
    [[nodiscard]] QString purpose() const
    {
        return m_purpose;
    }
    [[nodiscard]] QQuickWindow *front() const
    {
        return m_windows.isEmpty() ? nullptr : m_windows.constFirst();
    }
    // To the window at the front, or to a new one when there is none.
    void request(const QStringList &arguments, const QString &purpose = {});
    // How another window of the application is made. It takes "arguments" from here.
    void setMaker(const std::function<void()> &maker);
    Q_INVOKABLE void openWindow(const QStringList &arguments = {}, const QString &purpose = {});
    // Each window tells that it is there. A window that closes goes away with everything in it.
    Q_INVOKABLE void add(QQuickWindow *window);
    // The program has something to do also without a window, and ends when it does not anymore.
    void setStays(bool stays);
    // This one gets the requests from now on, and comes to the front in the place of the last used one.
    Q_INVOKABLE void prefer(QQuickWindow *window);
    // The compositor allows it when a person asked for it, which the token of the request tells.
    Q_INVOKABLE void bringToFront(QQuickWindow *window) const;

Q_SIGNALS:
    void requested();
    void frontChanged();

private:
    AppHost() = default;
    void forget(QObject *window);

    QStringList m_arguments;
    QString m_purpose;
    QList<QQuickWindow *> m_windows; // The last used one first.
    std::function<void()> m_maker;
};

struct AppIdentity {
    QString name;   // "Settings", of org.orla.Settings: its desktop entry, its windows and its name in the session bus.
    QString module; // Its QML module, whose type Main is its window.
    QString usage;  // Of its arguments.
    bool opensFiles = false; // Its arguments are files and folders, and come as addresses.
    bool hasManyWindows = false;
    QStringList purposes{};                      // Each one is also an option of the command line.
    std::function<void(QQmlEngine &)> prepare{}; // What its QML needs besides of the modules.
};

// All that the main function of an application of Orla does. Returns its exit code.
int runApplication(int argc, char **argv, const AppIdentity &identity);
} // namespace Orla
