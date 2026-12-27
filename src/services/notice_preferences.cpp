#include "notice_preferences.h"

#include "appearance_settings.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr qsizetype mostSenders = 100;
constexpr qsizetype longestSender = 200;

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
    NoticeChoices next = m_choices.values();
    if (!isSender(sender) || next.known.contains(sender)) {
        return;
    }
    if (next.known.size() >= mostSenders) {
        next.known.removeFirst();
    }
    next.known.append(sender);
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
