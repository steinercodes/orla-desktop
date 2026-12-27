#include "autostart.h"

#include "app_catalog.h"

#include <KConfig>
#include <KConfigGroup>
#include <KService>

#include <QDir>
#include <QFile>
#include <QStandardPaths>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
const QString entry = u"Desktop Entry"_s;
const QString idKey = u"X-Orla-Application"_s;
// systemd opens what is in this folder by itself, and Orla does too: the application would be there twice.
const QString skipKey = u"X-systemd-skip"_s;
} // namespace

Autostart::Autostart(QString directory) : m_directory(std::move(directory)) {}

QString Autostart::defaultDirectory()
{
    return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/autostart"_L1;
}

QString Autostart::fileOf(const QString &id) const
{
    return m_directory + "/orla-"_L1 + QString(id).replace(u'/', u'-');
}

QStringList Autostart::applications() const
{
    QStringList result;
    const QStringList files = QDir(m_directory).entryList({u"orla-*.desktop"_s}, QDir::Files, QDir::Name);
    for (const QString &file : files) {
        const KConfig config(m_directory + u'/' + file, KConfig::SimpleConfig);
        const KConfigGroup group = config.group(entry);
        const QString id = group.readEntry(idKey);
        if (!id.isEmpty() && !group.readEntry("Hidden", false) && !result.contains(id)) {
            result.append(id);
        }
    }
    return result;
}

bool Autostart::add(const AppCatalog &catalog, const QString &id) const
{
    const Application *application = catalog.find(id);
    const KService::Ptr service = KService::serviceByStorageId(id);
    if (!application || !service || !QDir().mkpath(m_directory)) {
        return false;
    }
    KConfig config(fileOf(id), KConfig::SimpleConfig);
    KConfigGroup group = config.group(entry);
    group.writeEntry("Type", "Application");
    group.writeEntry("Name", application->name);
    // Orla opens the application of this id, so that a new version of it can change its command. This one is only for
    // who reads the file.
    group.writeEntry("Exec", service->exec());
    group.writeEntry("OnlyShowIn", "Orla;");
    group.writeEntry(idKey, id);
    group.writeEntry(skipKey, true);
    return config.syncNow();
}

void Autostart::repair() const
{
    const QStringList files = QDir(m_directory).entryList({u"orla-*.desktop"_s}, QDir::Files);
    for (const QString &file : files) {
        KConfig config(m_directory + u'/' + file, KConfig::SimpleConfig);
        KConfigGroup group = config.group(entry);
        if (group.hasKey(idKey) && !group.readEntry(skipKey, false)) {
            group.writeEntry(skipKey, true);
            config.syncNow();
        }
    }
}

bool Autostart::remove(const QString &id) const
{
    const QString file = fileOf(id);
    return !QFile::exists(file) || QFile::remove(file);
}
} // namespace Orla
