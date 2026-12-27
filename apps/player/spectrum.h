#pragma once

#include <QObject>
#include <QVector4D>
#include <QtQmlIntegration/qqmlintegration.h>

#include <array>
#include <span>

namespace Orla
{
// How the four waves of the stage move with the sound: design/Midia.dc.html, with the analyser of the browser that it
// has in design/orla-media.js. One place for each: how strong its band is now, from 0 to 1.
class Spectrum : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("It is of the player")
    Q_PROPERTY(QVector4D strength READ strength NOTIFY moved)
    Q_PROPERTY(double phase READ phase NOTIFY moved)

public:
    static constexpr int rate = 48000; // Samples in a second.
    static constexpr int window = 256;
    static constexpr int bins = 80; // The higher ones move nothing.

    using QObject::QObject;

    [[nodiscard]] QVector4D strength() const
    {
        return m_strength;
    }
    [[nodiscard]] double phase() const
    {
        return m_phase;
    }
    // What is heard now. Only the end of it counts.
    void hear(std::span<const float> sound);
    // Nothing is heard until the next sound.
    void silence();
    // Another "seconds" went by.
    Q_INVOKABLE void advance(double seconds);

Q_SIGNALS:
    void moved();

private:
    [[nodiscard]] std::array<float, 4> bands();

    std::array<float, window> m_sound{};
    std::array<float, bins> m_smooth{};
    QVector4D m_strength;
    double m_phase = 0;
};
} // namespace Orla
