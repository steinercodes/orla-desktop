#pragma once

#include "style_miniature.h"

#include <QObject>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// The styles of the design, for QML.
class StyleCatalog : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Styles)
    QML_SINGLETON
    Q_PROPERTY(QStringList ids READ ids CONSTANT)

public:
    using QObject::QObject;

    [[nodiscard]] static QStringList ids();
    Q_INVOKABLE [[nodiscard]] static Orla::Arrangement arrangement(const QString &id);
    Q_INVOKABLE [[nodiscard]] static int windowRadius(const QString &id);
    Q_INVOKABLE [[nodiscard]] static QList<Orla::MiniaturePart> parts(const Orla::Arrangement &arrangement,
                                                                      int windowRadius);
};
} // namespace Orla
