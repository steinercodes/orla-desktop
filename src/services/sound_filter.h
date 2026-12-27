#pragma once

#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Puts the equalizer and the mono sound in the way of what is heard, with a program of its own ("orla-sound-filter").
// It only exists while one of them is in use. Without it the sound goes straight to the output.
class SoundFilter : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QList<int> gains MEMBER m_gains NOTIFY changed)
    Q_PROPERTY(bool mono MEMBER m_mono NOTIFY changed)
    // Whether there is a sound server.
    Q_PROPERTY(bool available MEMBER m_available NOTIFY changed)

public:
    explicit SoundFilter(QObject *parent = nullptr);
    ~SoundFilter() override;
    Q_DISABLE_COPY_MOVE(SoundFilter)

Q_SIGNALS:
    void changed();

private:
    void update();
    void ended();
    [[nodiscard]] bool isNeeded() const;

    QList<int> m_gains;
    bool m_mono = false;
    bool m_available = false;
    QProcess m_process;
    QTimer m_retry;
    QByteArray m_sent;
    bool m_leaving = false;
};
} // namespace Orla
