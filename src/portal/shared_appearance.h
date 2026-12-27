#pragma once

#include <QColor>
#include <QObject>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// What the applications of others can follow of the appearance of Orla. Main.qml keeps it equal to Theme.
class SharedAppearance : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The program has one")
    Q_PROPERTY(bool dark MEMBER m_dark NOTIFY changed)
    Q_PROPERTY(QColor accent MEMBER m_accent NOTIFY changed)
    Q_PROPERTY(bool highContrast MEMBER m_highContrast NOTIFY changed)
    Q_PROPERTY(bool reducedMotion MEMBER m_reducedMotion NOTIFY changed)

public:
    using QObject::QObject;

    // The keys of org.freedesktop.appearance, as org.freedesktop.impl.portal.Settings describes them.
    [[nodiscard]] QVariantMap values() const;

Q_SIGNALS:
    void changed();

private:
    bool m_dark = false;
    QColor m_accent;
    bool m_highContrast = false;
    bool m_reducedMotion = false;
};
} // namespace Orla
