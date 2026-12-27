#pragma once

#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// What the computer really is, without anything that identifies it on a network.
class SystemFacts : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(System)
    QML_SINGLETON
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString product READ product CONSTANT)
    Q_PROPERTY(QString processors READ processors CONSTANT)
    // The size of each screen, in its own pixels.
    Q_PROPERTY(QString screens READ screens NOTIFY screensChanged)

public:
    explicit SystemFacts(QObject *parent = nullptr);

    [[nodiscard]] static QString version();
    [[nodiscard]] static QString product();
    [[nodiscard]] static QString processors();
    [[nodiscard]] static QString screens();

Q_SIGNALS:
    void screensChanged();
};
} // namespace Orla
