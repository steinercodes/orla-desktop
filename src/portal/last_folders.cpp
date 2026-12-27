#include "last_folders.h"

#include <KConfigGroup>

#include <QFileInfo>

#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto group = "LastFolders"_L1;

// With this before it, no id looks like a comment of the file.
QString keyOf(const QString &application)
{
    return u"app/"_s + application;
}
} // namespace

LastFolders::LastFolders(KSharedConfig::Ptr config) : m_config(std::move(config)) {}

QUrl LastFolders::of(const QString &application) const
{
    if (application.isEmpty()) {
        return {};
    }
    const QString path = m_config->group(group).readEntry(keyOf(application), QString());
    return QFileInfo(path).isAbsolute() && QFileInfo(path).isDir() ? QUrl::fromLocalFile(path) : QUrl();
}

void LastFolders::remember(const QString &application, const QUrl &folder)
{
    if (application.isEmpty() || !folder.isLocalFile()) {
        return;
    }
    KConfigGroup folders = m_config->group(group);
    const QString key = keyOf(application);
    if (!folders.hasKey(key) && folders.keyList().size() >= most) {
        folders.deleteEntry(folders.keyList().constFirst());
    }
    folders.writeEntry(key, folder.toLocalFile());
    m_config->syncNow();
}
} // namespace Orla
