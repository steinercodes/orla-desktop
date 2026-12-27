#pragma once

#include <KSharedConfig>

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// The large pointer. KWin draws the pointer, with the size that is in the file of KDE for the mouse, so the size that
// was there before is kept with the preferences of Orla, and goes back to its place.
class PointerSize : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(bool big READ isBig WRITE setBig NOTIFY bigChanged)

public:
    static constexpr int bigSize = 48; // The largest one of every theme of pointers. The usual one is 24.

    explicit PointerSize(QObject *parent = nullptr);

    [[nodiscard]] bool isBig() const;
    void setBig(bool big);

Q_SIGNALS:
    void bigChanged();

private:
    KSharedConfig::Ptr m_config;
};
} // namespace Orla
