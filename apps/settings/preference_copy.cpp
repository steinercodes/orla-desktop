#include "preference_copy.h"

#include "appearance_settings.h"
#include "desktop.h"
#include "file_preferences.h"
#include "file_texts.h"
#include "lock_preferences.h"
#include "night_light.h"
#include "notice_preferences.h"
#include "power_preferences.h"
#include "sound_preferences.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlEngine>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto kind = "org.orla.preferences"_L1;
constexpr int format = 1;

template <typename Values>
Entries entriesOf(const KConfigGroup &group)
{
    return Values::read(group).entries();
}

QString valueOf(const Entries &entries, const QString &name)
{
    const auto found = std::ranges::find(entries, name, &Entries::value_type::first);
    return found == entries.cend() ? QString() : found->second;
}
} // namespace

PreferenceCopy::PreferenceCopy(KSharedConfig::Ptr config, ShortcutList *shortcuts, QObject *parent)
    : QObject(parent), m_config(std::move(config)), m_shortcuts(shortcuts)
{
}

PreferenceCopy *PreferenceCopy::create(QQmlEngine *engine, QJSEngine *)
{
    return new PreferenceCopy(AppearanceSettings::openConfig(),
                              engine->singletonInstance<ShortcutList *>("Orla.SettingsApp", "GlobalKeys"), engine);
}

const QList<PreferenceCopy::Group> &PreferenceCopy::groups()
{
    static const QList<Group> all{
        {.name = u"Appearance"_s, .read = entriesOf<Appearance>},
        // That the person was welcomed is something that happened.
        {.name = u"Desktop"_s, .read = entriesOf<Desktop>, .without = {u"Welcomed"_s}, .kept = {u"OwnStyles"_s}},
        {.name = u"Files"_s, .read = entriesOf<FileValues>},
        {.name = u"Sound"_s, .read = entriesOf<SoundPreferences>},
        {.name = u"NightLight"_s, .read = entriesOf<NightPreferences>},
        {.name = u"Power"_s, .read = entriesOf<PowerValues>},
        {.name = u"Lock"_s, .read = entriesOf<LockValues>},
        // Which applications sent a notice is something that happened.
        {.name = u"Notices"_s, .read = entriesOf<NoticeChoices>, .without = {u"Known"_s}},
    };
    return all;
}

QByteArray PreferenceCopy::text() const
{
    // The rest of Orla wrote there meanwhile.
    m_config->reparseConfiguration();
    QJsonObject preferences;
    for (const Group &group : groups()) {
        QJsonObject values;
        const Entries entries = group.read(m_config->group(group.name));
        for (const auto &[name, value] : entries) {
            if (!group.without.contains(name)) {
                values.insert(name, value);
            }
        }
        preferences.insert(group.name, values);
    }
    if (m_shortcuts && m_shortcuts->isAvailable()) {
        preferences.insert(u"Shortcuts"_s, QJsonObject::fromVariantMap(m_shortcuts->ownKeys()));
    }
    return QJsonDocument({{u"kind"_s, kind},
                          {u"format"_s, format},
                          {u"version"_s, u"" ORLA_VERSION ""_s},
                          {u"saved"_s, QDateTime::currentDateTime().toString(Qt::ISODate)},
                          {u"preferences"_s, preferences}})
        .toJson();
}

void PreferenceCopy::save(const QUrl &folder, const QString &name)
{
    const QDir place(folder.toLocalFile());
    QFile file(place.filePath(freeName(name, false, [&place](const QString &one) { return place.exists(one); })));
    const QByteArray content = text();
    // A new one, so that nothing is lost when another program just made one with this name.
    const bool isNew = folder.isLocalFile() &&
                       file.open(QIODevice::WriteOnly | QIODevice::NewOnly, QFile::ReadOwner | QFile::WriteOwner);
    if (isNew && file.write(content) == content.size() && file.flush()) {
        file.close();
        Q_EMIT saved(QUrl::fromLocalFile(file.fileName()));
        return;
    }
    if (isNew) {
        file.remove();
    }
    Q_EMIT failed(tr("The copy could not be stored: %1").arg(file.errorString()));
}

bool PreferenceCopy::look(const QUrl &file)
{
    m_found.clear();
    m_keys.reset();
    m_ignored = 0;

    const QString strange = tr("This file does not have preferences of Orla");
    // Not a pipe, which could never end.
    if (const QFileInfo info(file.toLocalFile()); !file.isLocalFile() || !info.isFile() || info.size() > longest) {
        Q_EMIT failed(strange);
        return false;
    }
    QFile source(file.toLocalFile());
    if (!source.open(QIODevice::ReadOnly)) {
        Q_EMIT failed(tr("This file could not be read"));
        return false;
    }
    const QJsonObject copy = QJsonDocument::fromJson(source.read(longest)).object();
    if (copy["kind"_L1] != kind || copy["format"_L1].toInt() < 1) {
        Q_EMIT failed(strange);
        return false;
    }

    // Read as the file of the preferences is: what is not understood there is not understood here.
    KConfig given(QString(), KConfig::SimpleConfig);
    const QJsonObject preferences = copy["preferences"_L1].toObject();
    int taken = 0;
    for (const Group &group : groups()) {
        const QJsonObject values = preferences[group.name].toObject();
        KConfigGroup trial = given.group(group.name);
        const Entries defaults = group.read(trial);
        for (auto value = values.begin(); value != values.end(); ++value) {
            trial.writeEntry(value.key(), value.value().toString());
        }
        const Entries understood = group.read(trial);
        Entries good;
        for (auto value = values.begin(); value != values.end(); ++value) {
            const QString text = valueOf(understood, value.key());
            const bool isKnown = std::ranges::contains(understood, value.key(), &Entries::value_type::first) &&
                                 !group.without.contains(value.key()) && value.value().isString();
            const bool isWhole = isKnown && text == value.value().toString();
            m_ignored += isWhole ? 0 : 1;
            // Of a list, what it understood of it.
            if (isWhole || (isKnown && text != valueOf(defaults, value.key()))) {
                good.append({value.key(), text});
                ++taken;
            }
        }
        m_found.insert(group.name, good);
    }
    if (preferences["Shortcuts"_L1].isObject()) {
        m_keys = preferences["Shortcuts"_L1].toObject().toVariantMap();
    }
    if (taken == 0) {
        Q_EMIT failed(strange);
        return false;
    }
    return true;
}

void PreferenceCopy::bring()
{
    if (m_found.isEmpty()) {
        return;
    }
    m_config->reparseConfiguration();
    for (const Group &group : groups()) {
        KConfigGroup values = m_config->group(group.name);
        const Entries before = group.read(values);
        const Entries found = m_found.value(group.name);
        for (const auto &[name, text] : found) {
            if (text != valueOf(before, name)) {
                values.writeEntry(name, text, KConfigBase::Notify);
            }
        }
    }
    const auto keys = std::exchange(m_keys, {});
    m_found.clear();
    if (!store()) {
        return;
    }
    if (keys && m_shortcuts && m_shortcuts->isAvailable()) {
        m_ignored += m_shortcuts->useKeys(*keys);
    }
    Q_EMIT brought(m_ignored);
}

void PreferenceCopy::restore()
{
    m_config->reparseConfiguration();
    for (const Group &group : groups()) {
        KConfigGroup values = m_config->group(group.name);
        const Entries entries = group.read(values);
        for (const auto &[name, text] : entries) {
            if (!group.without.contains(name) && !group.kept.contains(name) && values.hasKey(name)) {
                values.deleteEntry(name, KConfigBase::Notify);
            }
        }
    }
    // It tells by itself when a key did not come back.
    if (store() && (!m_shortcuts || !m_shortcuts->isAvailable() || m_shortcuts->restore())) {
        Q_EMIT restored();
    }
}

bool PreferenceCopy::store()
{
    // All of them at once: a new file takes the place of the old one. The safe mode has none.
    if (m_config->name().isEmpty() || m_config->syncNow()) {
        return true;
    }
    m_config->markAsClean();
    m_config->reparseConfiguration();
    Q_EMIT failed(tr("The change could not be saved"));
    return false;
}
} // namespace Orla
