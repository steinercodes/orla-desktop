#include "stopwatch.h"

#include "appearance_settings.h"

#include <QQmlEngine>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
StopwatchValues StopwatchValues::read(const KConfigGroup &group)
{
    bool isNumber = false;
    StopwatchValues values{.kept = group.readEntry("Kept", QString()).toLongLong(&isNumber),
                           .started = Moment::parse(group.readEntry("Started", QString()))};
    const QStringList laps = group.readEntry("Laps", QString()).split(u' ', Qt::SkipEmptyParts);
    for (const QString &lap : laps) {
        values.laps.append(lap.toLongLong(&isNumber));
        if (!isNumber) {
            values.laps.clear();
            break;
        }
    }
    return values.isValid() ? values : StopwatchValues();
}

Entries StopwatchValues::entries() const
{
    QStringList texts;
    for (const qint64 lap : laps) {
        texts.append(QString::number(lap));
    }
    return {{u"Kept"_s, QString::number(kept)},
            {u"Started"_s, started ? started->text() : QString()},
            {u"Laps"_s, texts.join(u' ')}};
}

bool StopwatchValues::isValid() const
{
    return kept >= 0 && laps.size() <= mostLaps && std::ranges::is_sorted(laps, std::ranges::greater()) &&
           (laps.isEmpty() || laps.constLast() >= 0);
}

Stopwatch::Stopwatch(const KSharedConfig::Ptr &config, MomentSource now, QObject *parent)
    : QObject(parent), m_config(config), m_stored(config, u"Stopwatch"_s), m_watcher(KConfigWatcher::create(config)),
      m_now(std::move(now))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_stored.name() && m_stored.reload()) {
            showLaps();
            Q_EMIT changed();
        }
    });
    showLaps();
}

Stopwatch *Stopwatch::create(QQmlEngine *engine, QJSEngine *)
{
    return new Stopwatch(AppearanceSettings::openConfig(), &Moment::now, engine);
}

qint64 Stopwatch::time() const
{
    const StopwatchValues &values = m_stored.values();
    return values.kept + (values.started ? values.started->until(m_now()) : 0);
}

void Stopwatch::toggle()
{
    refresh();
    StopwatchValues next = m_stored.values();
    if (next.started) {
        next.kept = time();
        next.started.reset();
    } else {
        next.started = m_now();
    }
    save(next);
}

void Stopwatch::lap()
{
    refresh();
    StopwatchValues next = m_stored.values();
    if (next.started && next.laps.size() < StopwatchValues::mostLaps) {
        next.laps.prepend(time());
        save(next);
    }
}

void Stopwatch::reset()
{
    refresh();
    save({});
}

// Another program may have changed it a moment ago.
void Stopwatch::refresh()
{
    m_config->reparseConfiguration();
    if (m_stored.reload()) {
        showLaps();
        Q_EMIT changed();
    }
}

void Stopwatch::save(const StopwatchValues &next)
{
    if (next != m_stored.values()) {
        const bool isSaved = m_stored.save(next);
        (void)m_stored.reload(); // What is stored is what counts.
        showLaps();
        Q_EMIT changed();
        if (!isSaved) {
            Q_EMIT saveFailed();
        }
    }
}

void Stopwatch::showLaps()
{
    const QList<qint64> &ends = m_stored.values().laps;
    QList<Lap> laps;
    for (qsizetype i = 0; i < ends.size(); ++i) {
        const qint64 before = i + 1 < ends.size() ? ends.at(i + 1) : 0;
        laps.append({.id = static_cast<int>(ends.size() - i), .own = ends.at(i) - before, .total = ends.at(i)});
    }
    if (laps.size() > 2) {
        const auto [fastest, slowest] = std::ranges::minmax(laps, {}, &Lap::own);
        for (Lap &lap : laps) {
            lap.fastest = lap.own == fastest.own;
            lap.slowest = !lap.fastest && lap.own == slowest.own;
        }
    }
    m_laps.setItems(laps);
}
} // namespace Orla
