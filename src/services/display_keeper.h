#pragma once

#include "displays.h"

#include <QDBusVariant>
#include <QTimer>

#include <chrono>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// Changes the monitors for the settings, as org.orla.Displays in the session bus. A change after which the picture may
// be gone goes back on its own, unless the person says that it stays. It is in the shell, so that this also happens
// when the settings close.
class DisplayKeeper : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_CLASSINFO("D-Bus Interface", "org.orla.Displays")
    // The person has to answer.
    Q_PROPERTY(bool waiting READ isWaiting NOTIFY changed)
    Q_PROPERTY(int seconds READ seconds NOTIFY changed)

public:
    static constexpr std::chrono::seconds time{15};

    DisplayKeeper(Displays *displays, ScreenAccess access, QObject *parent = nullptr);
    static DisplayKeeper *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isWaiting() const
    {
        return !m_before.isNull();
    }
    [[nodiscard]] int seconds() const
    {
        return m_seconds;
    }

    Q_INVOKABLE void keep();
    Q_INVOKABLE void undo();

public Q_SLOTS:
    // False when the monitor does not have what it asks for.
    Q_SCRIPTABLE bool Change(const QString &id, const QString &what, const QDBusVariant &value);

Q_SIGNALS:
    void changed();
    // The compositor did not accept it.
    void failed();

private:
    void write(const KScreen::ConfigPtr &config, const std::function<void(bool done)> &then);
    void wait();
    void giveBack(const KScreen::ConfigPtr &before);
    void look();

    Displays *m_displays;
    ScreenAccess m_access;
    KScreen::ConfigPtr m_before; // What comes back.
    // The same, while one of them is not there: the compositor would give it the refused values when it returns.
    KScreen::ConfigPtr m_absent;
    QTimer m_second;
    int m_seconds = 0;
    bool m_writing = false;
};
} // namespace Orla
