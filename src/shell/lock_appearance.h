#pragma once

#include <QObject>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Writes how the lock screen looks, and when it comes, where the lock of the compositor reads it. So the lock screen
// has the appearance of the person also when the shell is not there to tell it.
class LockAppearance : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // By the names of src/lock/package/contents/lockscreen/config.xml.
    Q_PROPERTY(QVariantMap values READ values WRITE setValues NOTIFY changed)
    // Without anybody, until the session locks itself, or 0 for never.
    Q_PROPERTY(int minutes READ minutes WRITE setMinutes NOTIFY changed)

public:
    explicit LockAppearance(QObject *parent = nullptr);

    [[nodiscard]] QVariantMap values() const
    {
        return m_values;
    }
    void setValues(const QVariantMap &values);
    [[nodiscard]] int minutes() const
    {
        return m_minutes;
    }
    void setMinutes(int minutes);

Q_SIGNALS:
    void changed();
    // The time is another one, and the lock has to read it.
    void timeWritten();

private:
    void plan();
    void write();

    QVariantMap m_values;
    int m_minutes = -1; // Until it is known.
    bool m_planned = false;
};
} // namespace Orla
