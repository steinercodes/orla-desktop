#include "file_preferences.h"

#include "appearance_settings.h"

#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
const QStringList &views()
{
    static const QStringList all{u"grid"_s, u"list"_s};
    return all;
}

const QStringList &orders()
{
    static const QStringList all{u"name"_s, u"type"_s, u"date"_s, u"size"_s};
    return all;
}
} // namespace

FileValues FileValues::read(const KConfigGroup &group)
{
    const auto text = [&group](const char *key) { return group.readEntry(key, QString()); };
    const FileValues defaults;
    return {.view = parseChoice(text("View"), views()).value_or(defaults.view),
            .sorting = parseChoice(text("Sorting"), orders()).value_or(defaults.sorting),
            .info = parseBool(text("Info")).value_or(defaults.info),
            .recents = parseBool(text("Recents")).value_or(defaults.recents),
            .oneClick = parseBool(text("OneClick")).value_or(defaults.oneClick),
            .hidden = parseBool(text("Hidden")).value_or(defaults.hidden)};
}

Entries FileValues::entries() const
{
    return {{u"View"_s, view},
            {u"Sorting"_s, sorting},
            {u"Info"_s, boolText(info)},
            {u"Recents"_s, boolText(recents)},
            {u"OneClick"_s, boolText(oneClick)},
            {u"Hidden"_s, boolText(hidden)}};
}

bool FileValues::isValid() const
{
    return views().contains(view) && orders().contains(sorting);
}

FilePreferences::FilePreferences(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_stored(config, u"Files"_s), m_watcher(KConfigWatcher::create(config))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_stored.name() && m_stored.reload()) {
            Q_EMIT changed();
        }
    });
}

FilePreferences *FilePreferences::create(QQmlEngine *engine, QJSEngine *)
{
    return new FilePreferences(AppearanceSettings::openConfig(), engine);
}

template <typename Value>
void FilePreferences::store(Value FileValues::*member, const Value &value)
{
    FileValues next = m_stored.values();
    next.*member = value;
    if (next == m_stored.values()) {
        return;
    }
    const bool isSaved = m_stored.save(next);
    (void)m_stored.reload(); // Also when it was not stored, to show what counts.
    Q_EMIT changed();
    if (!isSaved) {
        Q_EMIT saveFailed();
    }
}

void FilePreferences::setView(const QString &view)
{
    store(&FileValues::view, view);
}
void FilePreferences::setSorting(const QString &sorting)
{
    store(&FileValues::sorting, sorting);
}
void FilePreferences::setInfo(bool shows)
{
    store(&FileValues::info, shows);
}
void FilePreferences::setRecents(bool shows)
{
    store(&FileValues::recents, shows);
}
void FilePreferences::setOneClick(bool opens)
{
    store(&FileValues::oneClick, opens);
}
void FilePreferences::setHidden(bool shows)
{
    store(&FileValues::hidden, shows);
}
} // namespace Orla
