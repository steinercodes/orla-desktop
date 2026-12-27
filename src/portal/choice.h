#pragma once

#include <QFlags>
#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// What a person can be asked to choose. The values of the first two are those of the source types in
// org.freedesktop.impl.portal.ScreenCast.
enum class ChoiceKind : quint8 { Monitor = 1, Window = 2, Application = 128 };
Q_DECLARE_FLAGS(ChoiceKinds, ChoiceKind)
Q_DECLARE_OPERATORS_FOR_FLAGS(ChoiceKinds)

struct Choice {
    Q_GADGET
    QML_VALUE_TYPE(choice)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString detail MEMBER detail)
    Q_PROPERTY(QString icon MEMBER icon)
    Q_PROPERTY(bool ownIcon MEMBER ownIcon)

public:
    QString id{};
    ChoiceKind kind = ChoiceKind::Window;
    QString name{};
    QString detail{}; // What tells two of the same name apart.
    QString icon{};   // Of an application.
    bool ownIcon = false;

    bool operator==(const Choice &) const = default;
};
} // namespace Orla
