#pragma once

#include "wall_timer.h"

#include <functional>

namespace Orla
{
// Whether a theme is dark now. The one named "time" is dark from 18:00 to 06:00, as O.dark() in design/orla-core.js.
class ThemeHours : public QObject
{
    Q_OBJECT

public:
    // The tests give another clock.
    explicit ThemeHours(std::function<QDateTime()> now = [] { return QDateTime::currentDateTime(); });

    [[nodiscard]] bool isDark() const
    {
        return m_dark;
    }
    // Says nothing about the change that this makes itself.
    void follow(const QString &theme);
    // When the hour changes the theme. Not valid when it never does.
    [[nodiscard]] QDateTime nextChange() const;
    // Whether the hour already changed it. Called by its timer, and by the tests.
    void look();

Q_SIGNALS:
    // Because of the hour.
    void changed();

private:
    void update();

    std::function<QDateTime()> m_now;
    QString m_theme;
    bool m_dark = false;
    WallTimer m_timer;
};
} // namespace Orla
