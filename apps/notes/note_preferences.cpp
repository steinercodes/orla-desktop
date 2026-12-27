#include "note_preferences.h"

#include "appearance_settings.h"

#include <QQmlEngine>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
NoteValues NoteValues::read(const KConfigGroup &group)
{
    const auto text = [&group](const char *key) { return group.readEntry(key, QString()); };
    const NoteValues defaults;
    return {.size = parseInt(text("Size"), {smallest, largest}).value_or(defaults.size),
            .fixedWidth = parseBool(text("FixedWidth")).value_or(defaults.fixedWidth),
            .wraps = parseBool(text("Wraps")).value_or(defaults.wraps)};
}

Entries NoteValues::entries() const
{
    return {{u"Size"_s, QString::number(size)}, {u"FixedWidth"_s, boolText(fixedWidth)}, {u"Wraps"_s, boolText(wraps)}};
}

bool NoteValues::isValid() const
{
    return size >= smallest && size <= largest;
}

NotePreferences::NotePreferences(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_stored(config, u"Notes"_s), m_watcher(KConfigWatcher::create(config))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        if (group.name() == m_stored.name() && m_stored.reload()) {
            Q_EMIT changed();
        }
    });
}

NotePreferences *NotePreferences::create(QQmlEngine *engine, QJSEngine *)
{
    return new NotePreferences(AppearanceSettings::openConfig(), engine);
}

void NotePreferences::store(const NoteValues &next)
{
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

void NotePreferences::setSize(int size)
{
    NoteValues next = m_stored.values();
    next.size = std::clamp(size, NoteValues::smallest, NoteValues::largest);
    store(next);
}

void NotePreferences::setFixedWidth(bool has)
{
    NoteValues next = m_stored.values();
    next.fixedWidth = has;
    store(next);
}

void NotePreferences::setWraps(bool wraps)
{
    NoteValues next = m_stored.values();
    next.wraps = wraps;
    store(next);
}
} // namespace Orla
