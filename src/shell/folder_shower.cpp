#include "folder_shower.h"

#include <QDBusConnection>
#include <QDBusError>
#include <QDir>
#include <QLoggingCategory>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcFolders, "orla.shell.folders")

namespace Orla
{
namespace
{
const QString service = u"org.freedesktop.FileManager1"_s;
const QString path = u"/org/freedesktop/FileManager1"_s;
constexpr qsizetype longestToken = 256;

bool isKnown(const QUrl &url)
{
    const bool isHere = url.host().isEmpty() || url.host() == "localhost"_L1;
    return url.isValid() && isHere && url.path().startsWith(u'/') &&
           (url.scheme() == "file"_L1 || url.scheme() == "trash"_L1);
}
// It becomes a variable of the program that opens.
QString safe(const QString &token)
{
    const bool isGood = token.size() <= longestToken &&
                        std::ranges::all_of(token, [](QChar letter) { return letter > u' ' && letter < u'\x7f'; });
    return isGood ? token : QString();
}
} // namespace

FolderShower::FolderShower(Ways ways, QObject *parent) : QObject(parent), m_ways(std::move(ways))
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(path, this, QDBusConnection::ExportAllSlots) || !bus.registerService(service)) {
        qCWarning(lcFolders) << "Other programs will show folders in another application:" << bus.lastError().message();
    }
}

FolderShower::~FolderShower()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.unregisterService(service);
    bus.unregisterObject(path);
}

QList<QUrl> FolderShower::known(const QStringList &addresses)
{
    QList<QUrl> result;
    for (const QString &address : addresses.first(std::min(addresses.size(), most))) {
        if (address.size() > longest) {
            continue;
        }
        QUrl url(address, QUrl::StrictMode);
        if (isKnown(url)) {
            url.setHost({});
            url.setPath(QDir::cleanPath(url.path()));
            result.append(url);
        }
    }
    return result;
}

void FolderShower::ShowFolders(const QStringList &addresses, const QString &activationToken)
{
    if (const QList<QUrl> folders = known(addresses); !folders.isEmpty()) {
        m_ways.showFolders(folders, safe(activationToken));
    }
}

void FolderShower::ShowItems(const QStringList &addresses, const QString &activationToken)
{
    if (const QList<QUrl> files = known(addresses); !files.isEmpty()) {
        m_ways.showFiles(files, false, safe(activationToken));
    }
}

void FolderShower::ShowItemProperties(const QStringList &addresses, const QString &activationToken)
{
    if (const QList<QUrl> files = known(addresses); !files.isEmpty()) {
        m_ways.showFiles(files, true, safe(activationToken));
    }
}
} // namespace Orla
