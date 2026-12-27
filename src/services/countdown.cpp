#include "countdown.h"

#include "appearance_settings.h"

#include <QQmlEngine>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
CountdownValues CountdownValues::read(const KConfigGroup &group)
{
    const int total = parseInt(group.readEntry("Total", QString()), range).value_or(CountdownValues().total);
    const qint64 whole = qint64(total) * 1000;
    bool isNumber = false;
    const qint64 left = group.readEntry("Left", QString()).toLongLong(&isNumber);
    return {.total = total,
            .left = isNumber && left >= 0 && left <= whole ? left : whole,
            .started = Moment::parse(group.readEntry("Started", QString()))};
}

Entries CountdownValues::entries() const
{
    return {{u"Total"_s, QString::number(total)},
            {u"Left"_s, QString::number(left)},
            {u"Started"_s, started ? started->text() : QString()}};
}

bool CountdownValues::isValid() const
{
    return range.contains(total) && left >= 0 && left <= qint64(total) * 1000;
}

Countdown::Countdown(const KSharedConfig::Ptr &config, MomentSource now, QObject *parent)
    : QObject(parent), m_config(config), m_stored(config, u"Timer"_s), m_watcher(KConfigWatcher::create(config)),
      m_now(std::move(now))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_stored.name() && m_stored.reload()) {
            Q_EMIT changed();
        }
    });
}

Countdown *Countdown::create(QQmlEngine *engine, QJSEngine *)
{
    return new Countdown(AppearanceSettings::openConfig(), &Moment::now, engine);
}

qint64 Countdown::left() const
{
    const CountdownValues &values = m_stored.values();
    return values.started ? std::max<qint64>(0, values.left - values.started->until(m_now())) : values.left;
}

qint64 Countdown::late() const
{
    const CountdownValues &values = m_stored.values();
    return values.started ? std::max<qint64>(0, values.started->until(m_now()) - values.left) : 0;
}

QDateTime Countdown::end() const
{
    return QDateTime::fromMSecsSinceEpoch(m_now().calendar + left() - late());
}

void Countdown::set(int seconds)
{
    refresh();
    const int total = std::clamp(seconds, CountdownValues::range.least, CountdownValues::range.most);
    save({.total = total, .left = qint64(total) * 1000});
}

void Countdown::toggle()
{
    refresh();
    CountdownValues next = m_stored.values();
    if (next.started) {
        next.left = left();
        next.started.reset();
    } else {
        next.left = next.left > 0 ? next.left : qint64(next.total) * 1000;
        next.started = m_now();
    }
    save(next);
}

void Countdown::reset()
{
    refresh();
    set(total());
}

bool Countdown::finish()
{
    refresh();
    if (!isRunning() || left() > 0) {
        return false;
    }
    save({.total = total(), .left = 0});
    return true;
}

// Another program may have changed it a moment ago.
void Countdown::refresh()
{
    m_config->reparseConfiguration();
    if (m_stored.reload()) {
        Q_EMIT changed();
    }
}

void Countdown::save(const CountdownValues &next)
{
    if (next == m_stored.values()) {
        return;
    }
    const bool isSaved = m_stored.save(next);
    (void)m_stored.reload(); // What is stored is what counts.
    Q_EMIT changed();
    if (!isSaved) {
        Q_EMIT saveFailed();
    }
}
} // namespace Orla
