#include "default_applications.h"

#include <KApplicationTrader>
#include <KConfig>
#include <KConfigGroup>
#include <KService>

#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
const QString linkType = u"x-scheme-handler/http"_s;

QStringList desktopNames()
{
    return qEnvironmentVariable("XDG_CURRENT_DESKTOP").toLower().split(u':', Qt::SkipEmptyParts);
}

QStringList idsOf(const KService::List &services)
{
    QStringList result;
    std::ranges::transform(services, std::back_inserter(result), &KService::storageId);
    return result;
}

bool isShown(const KService::Ptr &service)
{
    return !service->noDisplay() && service->showInCurrentDesktop();
}

// For this type of file or of address.
QString chosenFor(const QString &type)
{
    QStringList files;
    const QStringList desktops = desktopNames();
    std::ranges::transform(desktops, std::back_inserter(files),
                           [](const QString &desktop) { return desktop + "-mimeapps.list"_L1; });
    files.append(u"mimeapps.list"_s);
    for (const QString &file : std::as_const(files)) {
        const KConfig choices(file, KConfig::NoGlobals);
        const QStringList chosen = choices.group(u"Default Applications"_s).readXdgListEntry(type);
        for (const QString &id : chosen) {
            if (const KService::Ptr service = KService::serviceByStorageId(id)) {
                return service->storageId();
            }
        }
    }
    return {};
}

QString firstInstalled(const QStringList &candidates)
{
    for (const QString &id : candidates) {
        if (const KService::Ptr service = KService::serviceByStorageId(id)) {
            return service->storageId();
        }
    }
    return {};
}

bool choose(const QStringList &types, const QString &id)
{
    const QString file = ownChoicesFile();
    if (file.isEmpty() || !KService::serviceByStorageId(id)) {
        return false;
    }
    KConfig choices(file, KConfig::SimpleConfig);
    KConfigGroup group = choices.group(u"Default Applications"_s);
    for (const QString &type : types) {
        group.writeXdgListEntry(type, {id});
    }
    return choices.syncNow();
}
} // namespace

QString chosenBrowser()
{
    return chosenFor(linkType);
}

QString folderViewer()
{
    const QString type = u"inode/directory"_s;
    const QString chosen = chosenFor(type);
    return !chosen.isEmpty() ? chosen
                             : idsOf(KApplicationTrader::queryByMimeType(type, [](const KService::Ptr &service) {
                                   return isShown(service) && service->categories().contains("FileManager"_L1);
                               })).value(0);
}

QString ownChoicesFile()
{
    const QStringList desktops = desktopNames();
    const auto own = std::ranges::find_if(desktops, [](const QString &name) { return name.startsWith("orla"_L1); });
    return own == desktops.cend() ? QString()
                                  : QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u'/' +
                                        *own + "-mimeapps.list"_L1;
}

bool chooseBrowser(const QString &id)
{
    return choose({linkType, u"x-scheme-handler/https"_s, u"text/html"_s, u"application/xhtml+xml"_s}, id);
}

QString proposedBrowser()
{
    return firstInstalled(QStringList{chosenBrowser(), u"firefox.desktop"_s} + installedBrowsers());
}

QString proposedTerminal(const QString &chosen)
{
    return firstInstalled(QStringList{chosen, u"Alacritty.desktop"_s, u"alacritty.desktop"_s} + installedTerminals());
}

QStringList applicationsFor(const QString &type)
{
    QStringList result = idsOf(KApplicationTrader::queryByMimeType(type, isShown));
    if (const QString chosen = chosenFor(type); !chosen.isEmpty()) {
        result.removeAll(chosen);
        result.prepend(chosen);
    }
    result.removeDuplicates();
    return result;
}

bool chooseApplication(const QString &type, const QString &id)
{
    return choose({type}, id);
}

QStringList installedBrowsers()
{
    return idsOf(KApplicationTrader::queryByMimeType(linkType, isShown));
}

QStringList installedTerminals()
{
    return idsOf(KApplicationTrader::query([](const KService::Ptr &service) {
        return isShown(service) && service->categories().contains("TerminalEmulator"_L1);
    }));
}
} // namespace Orla
