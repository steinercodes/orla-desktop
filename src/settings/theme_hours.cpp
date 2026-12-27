#include "theme_hours.h"

#include "time_zone.h"

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int evening = 18;
constexpr int morning = 6;
} // namespace

ThemeHours::ThemeHours(std::function<QDateTime()> now) : m_now(std::move(now))
{
    connect(&m_timer, &WallTimer::reached, this, &ThemeHours::look);
    connect(&TimeZone::ofThisComputer(), &TimeZone::changed, this, &ThemeHours::look);
}

void ThemeHours::follow(const QString &theme)
{
    if (theme != m_theme) {
        m_theme = theme;
        update();
    }
}

QDateTime ThemeHours::nextChange() const
{
    if (m_theme != "time"_L1) {
        return {};
    }
    const QDateTime now = m_now();
    const int hour = now.time().hour();
    return {now.date().addDays(hour < evening ? 0 : 1),
            QTime(hour >= morning && hour < evening ? evening : morning, 0)};
}

void ThemeHours::look()
{
    const bool before = m_dark;
    update();
    if (m_dark != before) {
        Q_EMIT changed();
    }
}

void ThemeHours::update()
{
    const int hour = m_now().time().hour();
    m_dark = m_theme == "dark"_L1 || (m_theme == "time"_L1 && (hour >= evening || hour < morning));
    if (const QDateTime next = nextChange(); next.isValid()) {
        m_timer.wakeAt(next);
    } else {
        m_timer.stop();
    }
}
} // namespace Orla
