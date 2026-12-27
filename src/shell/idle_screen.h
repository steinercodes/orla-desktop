#pragma once

#include <KScreenDpms/Dpms>

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Turns the monitors off when nobody uses the computer. The compositor turns them on again with the first key or
// motion, and a program that plays a video keeps them on.
class IdleScreen : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    // Milliseconds without anybody, or 0 for never.
    Q_PROPERTY(int time READ time WRITE setTime NOTIFY timeChanged)

public:
    explicit IdleScreen(QObject *parent = nullptr);
    ~IdleScreen() override;
    Q_DISABLE_COPY_MOVE(IdleScreen)

    [[nodiscard]] int time() const
    {
        return m_time;
    }
    void setTime(int milliseconds);

Q_SIGNALS:
    void timeChanged();

private:
    KScreen::Dpms m_monitors;
    int m_time = 0;
    int m_timeout = 0; // The number that KIdleTime gave to it.
};
} // namespace Orla
