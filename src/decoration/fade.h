#pragma once

#include <QVariantAnimation>

namespace Orla
{
// From 0 to 1 and back, as a CSS transition.
class Fade : public QVariantAnimation
{
public:
    using QVariantAnimation::QVariantAnimation;

    [[nodiscard]] qreal level() const
    {
        return m_level;
    }
    void go(bool on, int duration)
    {
        const qreal target = on ? 1 : 0;
        if (target == m_target) {
            return;
        }
        m_target = target;
        stop();
        setStartValue(m_level);
        setEndValue(target);
        setDuration(duration);
        start();
    }

protected:
    void updateCurrentValue(const QVariant &value) override
    {
        m_level = value.toReal();
    }

private:
    qreal m_level = 0;
    qreal m_target = 0;
};
} // namespace Orla
