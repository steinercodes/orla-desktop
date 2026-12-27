#include "notice_preferences.h"

#include "appearance_settings.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QQmlEngine>

#include <algorithm>
#include <chrono>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr qsizetype mostSenders = 100;
constexpr qsizetype longestSender = 200;
constexpr std::chrono::seconds pauseToStore{1};

bool isSender(const QString &sender)
{
    return !sender.isEmpty() && sender.size() <= longestSender;
}

// A name may have any character, so they are not separated by one.
QString listText(const QStringList &list)
{
    return QString::fromUtf8(QJsonDocument(QJsonArray::fromStringList(list)).toJson(QJsonDocument::Compact));
}

QStringList parseList(const QString &text)
{
    QStringList list;
    for (const auto &value : QJsonDocument::fromJson(text.toUtf8()).array()) {
        if (const QString sender = value.toString();
            isSender(sender) && !list.contains(sender) && list.size() < mostSenders) {
            list.append(sender);
        }
    }
    return list;
}
} // namespace

NoticeChoices NoticeChoices::read(const KConfigGroup &group)
{
    const auto text = [&group](const char *key) { return group.readEntry(key, QString()); };
    return {.quiet = parseBool(text("Quiet")).value_or(false),
            .muted = parseList(text("Muted")),
            .known = parseList(text("Known"))};
}

Entries NoticeChoices::entries() const
{
    return {{u"Quiet"_s, boolText(quiet)}, {u"Muted"_s, listText(muted)}, {u"Known"_s, listText(known)}};
}

bool NoticeChoices::isValid() const
{
    return muted.size() <= mostSenders && known.size() <= mostSenders && std::ranges::all_of(muted, isSender) &&
           std::ranges::all_of(known, isSender);
}

NoticePreferences::NoticePreferences(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_choices(config, u"Notices"_s), m_watcher(KConfigWatcher::create(config))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_choices.name() && m_choices.reload()) {
            Q_EMIT changed();
        }
    });
    m_pause.setSingleShot(true);
    m_pause.setInterval(pauseToStore);
    connect(&m_pause, &QTimer::timeout, this, &NoticePreferences::storeMet);
}

NoticePreferences *NoticePreferences::create(QQmlEngine *engine, QJSEngine *)
{
    return new NoticePreferences(AppearanceSettings::openConfig(), engine);
}

void NoticePreferences::setQuiet(bool quiet)
{
    NoticeChoices next = m_choices.values();
    next.quiet = quiet;
    save(next);
}

void NoticePreferences::setMuted(const QString &sender, bool muted)
{
    if (muted == isMuted(sender)) {
        return;
    }
    NoticeChoices next = m_choices.values();
    if (muted) {
        next.muted.append(sender);
    } else {
        next.muted.removeAll(sender);
    }
    save(next);
}

void NoticePreferences::meet(const QString &sender)
{
    if (!isSender(sender) || known().contains(sender) || m_met.contains(sender)) {
        return;
    }
    if (m_met.size() >= mostSenders) {
        m_met.removeFirst();
    }
    m_met.append(sender);
    if (!m_pause.isActive()) {
        m_pause.start();
    }
}

void NoticePreferences::storeMet()
{
    NoticeChoices next = m_choices.values();
    for (const QString &sender : std::exchange(m_met, {})) {
        if (next.known.contains(sender)) {
            continue;
        }
        if (next.known.size() >= mostSenders) {
            // A script may have another name each time. The applications of the person are worth more than it.
            const auto script =
                std::ranges::find_if(next.known, [](const QString &one) { return one.startsWith("name:"_L1); });
            next.known.erase(script == next.known.end() ? next.known.begin() : script);
        }
        next.known.append(sender);
    }
    save(next);
}

void NoticePreferences::save(const NoticeChoices &next)
{
    if (next == m_choices.values()) {
        return;
    }
    (void)m_choices.save(next);
    (void)m_choices.reload(); // Also when it was not stored, to show what counts.
    Q_EMIT changed();
}
} // namespace Orla
