#pragma once

#include <QDBusContext>
#include <QHash>
#include <QObject>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Where the lock screen, which is another program, asks what it may show, and tells what the person wants:
// org.orla.Lock in the session bus. It answers only while the session is locked. Any program of the account can also
// ask, so nothing that the person chose to hide gets here.
class LockPlace : public QObject, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT
    Q_CLASSINFO("D-Bus Interface", "org.orla.Lock")
    // What there is to show, or empty while the session is open. A notice with an "icon", the one of an installed
    // application, leaves with a picture of it, because the lock screen does not look for files.
    Q_PROPERTY(QVariantMap content READ content WRITE setContent NOTIFY changed)

public:
    static constexpr int iconSize = 72; // Pixels: twice the one of the design.

    explicit LockPlace(QObject *parent = nullptr);

    [[nodiscard]] QVariantMap content() const
    {
        return m_content;
    }
    void setContent(const QVariantMap &content);

public Q_SLOTS:
    // JSON.
    [[nodiscard]] Q_SCRIPTABLE QString Content();
    // One of LockContent.qml.
    Q_SCRIPTABLE void Act(const QString &action);

Q_SIGNALS:
    void changed();
    void acted(const QString &action);
    // To ask again. It does not tell what, because everybody hears it.
    Q_SCRIPTABLE void ContentChanged();

private:
    [[nodiscard]] QString picture(const QString &icon);

    QVariantMap m_content;
    QHash<QString, QString> m_pictures; // While the session is locked.
};
} // namespace Orla
