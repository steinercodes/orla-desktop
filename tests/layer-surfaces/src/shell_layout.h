#pragma once

#include <QObject>
#include <QRect>
#include <QSize>
#include <QtQmlIntegration/qqmlintegration.h>

namespace orla::proof
{

// Geometry of the "Ilhas" style, following O.L() in design/orla-janelas.js and
// .strip/.isl/.dock in design/orla-kit.css. All values are logical pixels.
struct ShellLayout {
    Q_GADGET
    QML_VALUE_TYPE(shellLayout)
    Q_PROPERTY(QRect leftIsland MEMBER leftIsland)
    Q_PROPERTY(QRect middleIsland MEMBER middleIsland)
    Q_PROPERTY(QRect rightIsland MEMBER rightIsland)
    Q_PROPERTY(QRect dock MEMBER dock)
    Q_PROPERTY(QRect workArea MEMBER workArea)
    Q_PROPERTY(int barHeight MEMBER barHeight)
    Q_PROPERTY(int barZone MEMBER barZone)
    Q_PROPERTY(int dockEdgeMargin MEMBER dockEdgeMargin)
    Q_PROPERTY(int dockZone MEMBER dockZone)
    Q_PROPERTY(int sideZone MEMBER sideZone)

public:
    QRect leftIsland;
    QRect middleIsland;
    QRect rightIsland;
    QRect dock;
    QRect workArea; // Expected geometry of a maximized window.
    int barHeight = 0;
    int barZone = 0;
    int dockEdgeMargin = 0;
    int dockZone = 0; // Excludes the margin, which the compositor adds.
    int sideZone = 0;
};

[[nodiscard]] ShellLayout islandsLayout(QSize screen);

class ShellGeometry : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    Q_INVOKABLE static orla::proof::ShellLayout islands(int width, int height)
    {
        return islandsLayout({width, height});
    }
};

} // namespace orla::proof
