#pragma once

#include <KWindowEffects>

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Whether KWin can blur what is behind its own windows now. BlurCapability of Orla.Surfaces is the same for programs.
class CompositorGlass : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    Q_INVOKABLE [[nodiscard]] bool isAvailable() const
    {
        return KWindowEffects::isEffectAvailable(KWindowEffects::BlurBehind);
    }
};
} // namespace Orla
