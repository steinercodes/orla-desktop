#pragma once

#include "desktop.h"

#include <QList>
#include <QRectF>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// A rectangle of the small picture of a style, which measures 160 x 100.
struct MiniaturePart {
    Q_GADGET
    QML_VALUE_TYPE(miniaturePart)
    Q_PROPERTY(QRectF area MEMBER area)
    Q_PROPERTY(QString color MEMBER color)
    Q_PROPERTY(double radius MEMBER radius)
    Q_PROPERTY(double opacity MEMBER opacity)
    Q_PROPERTY(bool raised MEMBER raised)
    Q_PROPERTY(int layer MEMBER layer)

public:
    QRectF area;
    // "frame", "sheet", "ink3", "accent", "selection2", "icon", or one of the six accents.
    QString color;
    double radius = 0; // In pixels, whatever the size of the picture.
    double opacity = 1;
    bool raised = false; // With a line and a shadow around it.
    int layer = 1;

    bool operator==(const MiniaturePart &) const = default;
};

// O.mini() of design/orla-janelas.js.
[[nodiscard]] QList<MiniaturePart> styleMiniature(const Arrangement &arrangement, int windowRadius);
} // namespace Orla
