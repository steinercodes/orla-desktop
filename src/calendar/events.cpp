#include "events.h"

#include "event_file.h"
#include "stored_values.h"
#include "time_zone.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QQmlEngine>
#include <QSaveFile>
#include <QStandardPaths>

#include <algorithm>
#include <optional>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(eventsLog, "orla.calendar.events", QtInfoMsg)

namespace Orla
{
namespace
{
constexpr qint64 largestFile = 8LL * 1024 * 1024;
constexpr qsizetype mostSteps = 50;
constexpr int delay = 100; // Milliseconds. Another program may write in several parts.

// Nothing when it cannot be read. A file that is not there is an empty one.
std::optional<QByteArray> contentOf(const QString &path)
{
    QFile file(path);
    if (!file.exists() && !QFileInfo(path).isSymbolicLink()) {
        return QByteArray();
    }
    if (file.size() > largestFile || !file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QByteArray content = file.read(largestFile + 1);
    return file.error() == QFileDevice::NoError && content.size() <= largestFile ? std::optional(content)
                                                                                 : std::nullopt;
}

std::optional<AgendaItem> checked(const QString &id, const QString &title, const QString &day, const QString &time,
                                  const QString &color)
{
    AgendaItem item{
        .id = id, .title = title.simplified().left(EventFile::longestTitle), .day = day, .time = time, .color = color};
    const bool isRight = !item.title.isEmpty() && QDate::fromString(day, Qt::ISODate).isValid() &&
                         (time.isEmpty() || QTime::fromString(time, u"HH:mm"_s).isValid());
    return isRight ? std::optional(item) : std::nullopt;
}
} // namespace

Events::Events(QString file, QObject *parent) : QObject(parent), m_file(std::move(file))
{
    if (m_file.isEmpty()) {
        return;
    }
    m_soon.setSingleShot(true);
    m_soon.setInterval(delay);
    connect(&m_soon, &QTimer::timeout, this, &Events::load);
    const auto lookSoon = [this] { m_soon.start(); };
    connect(&m_watch, &KDirWatch::dirty, this, lookSoon);
    connect(&m_watch, &KDirWatch::created, this, lookSoon);
    connect(&m_watch, &KDirWatch::deleted, this, lookSoon);
    // An event of another program may have a time zone.
    connect(&TimeZone::ofThisComputer(), &TimeZone::changed, this, &Events::load);
    // The folder, because a file that is replaced as a whole is another one, and may not be there yet.
    m_watch.addDir(QFileInfo(m_file).path(), KDirWatch::WatchFiles);
    load();
}

Events *Events::create(QQmlEngine *engine, QJSEngine *)
{
    return new Events(usesDefaultPreferences() ? QString() : usualFile(), engine);
}

QString Events::usualFile()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/orla/calendar.ics"_L1;
}

AgendaItem Events::named(const QString &id) const
{
    for (const QList<AgendaItem> &day : m_days) {
        if (const auto found = std::ranges::find(day, id, &AgendaItem::id); found != day.cend()) {
            return *found;
        }
    }
    return {};
}

void Events::load()
{
    const std::optional<QByteArray> content = contentOf(m_file);
    if (!content) {
        if (m_problem != Problem::Unreadable) {
            qCWarning(eventsLog) << "The calendar cannot be read:" << m_file;
        }
        show(EventFile(), Problem::Unreadable);
        return;
    }
    const EventFile file(*content);
    show(file, file.isDamaged() ? Problem::Damaged : Problem::None);
}

void Events::show(const EventFile &file, Problem problem)
{
    QHash<QString, QList<AgendaItem>> days;
    const QList<AgendaItem> all = file.events();
    for (const AgendaItem &item : all) {
        days[item.day].append(item);
    }
    for (QList<AgendaItem> &day : days) {
        std::ranges::stable_sort(day, {}, &AgendaItem::time);
    }
    if (days != m_days || problem != m_problem) {
        m_days = std::move(days);
        m_problem = problem;
        Q_EMIT changed();
    }
}

// From what is in the file now, which another program may have changed a moment ago.
QString Events::store(const std::function<QString(EventFile &)> &what)
{
    const std::optional<QByteArray> content = m_file.isEmpty() ? std::nullopt : contentOf(m_file);
    if (!content) {
        Q_EMIT saveFailed();
        return {};
    }
    EventFile calendar(*content);
    const bool isDamaged = calendar.isDamaged();
    QString id = what(calendar);
    if (id.isEmpty()) {
        load();
        Q_EMIT saveFailed();
        return {};
    }
    const QFileInfo place(m_file);
    QDir().mkpath(place.path());
    if (isDamaged) {
        const QString aside =
            u"%1/%2-damaged-%3.%4"_s.arg(place.path(), place.completeBaseName(),
                                         QDateTime::currentDateTime().toString(u"yyyyMMdd-HHmmss"_s), place.suffix());
        if (!QFile::copy(m_file, aside)) {
            Q_EMIT saveFailed();
            return {};
        }
    }
    QSaveFile file(m_file);
    // Before anything is in it.
    if (!file.open(QIODevice::WriteOnly) || !file.setPermissions(QFile::ReadOwner | QFile::WriteOwner) ||
        file.write(calendar.text()) < 0 || !file.commit()) {
        qCWarning(eventsLog) << "The calendar was not stored:" << file.errorString();
        Q_EMIT saveFailed();
        return {};
    }
    show(calendar, Problem::None);
    return id;
}

// And remembers how to take it back.
bool Events::keep(const QString &id, const std::function<QString(EventFile &)> &what)
{
    Step step;
    step.id = store([&](EventFile &file) {
        step.before = id.isEmpty() ? QByteArray() : file.event(id);
        return what(file);
    });
    if (step.id.isEmpty()) {
        return false;
    }
    m_steps.append(step);
    if (m_steps.size() > mostSteps) {
        m_steps.removeFirst();
    }
    return true;
}

bool Events::add(const QString &title, const QString &day, const QString &time, const QString &color)
{
    const auto item = checked({}, title, day, time, color);
    return item && keep({}, [&item](EventFile &file) { return file.add(*item); });
}

bool Events::change(const QString &id, const QString &title, const QString &day, const QString &time,
                    const QString &color)
{
    const auto item = checked(id, title, day, time, color);
    return item && keep(id, [&item](EventFile &file) { return file.change(*item) ? item->id : QString(); });
}

bool Events::move(const QString &id, const QString &day)
{
    const AgendaItem item = named(id);
    return change(id, item.title, day, item.time, item.color);
}

bool Events::remove(const QString &id)
{
    return keep(id, [&id](EventFile &file) { return file.remove(id) ? id : QString(); });
}

QString Events::undo()
{
    if (m_steps.isEmpty()) {
        return {};
    }
    const Step step = m_steps.constLast();
    const QString day = named(step.id).day;
    if (store([&step](EventFile &file) { return file.put(step.id, step.before) ? step.id : QString(); }).isEmpty()) {
        return {};
    }
    m_steps.removeLast();
    const QString now = named(step.id).day;
    return now.isEmpty() ? day : now;
}
} // namespace Orla
