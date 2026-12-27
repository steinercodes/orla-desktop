#include "file_opener.h"

#include "activation_token.h"
#include "appearance_settings.h"
#include "default_applications.h"
#include "desktop_settings.h"
#include "open_application.h"

#include <KApplicationTrader>
#include <KService>

#include <QCollator>
#include <QMap>
#include <QMimeDatabase>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto ownPrefix = "org.orla."_L1;
const QString plainText = u"text/plain"_s;

FileApplication describe(const KService &service)
{
    const bool isOwn = service.icon().startsWith(ownPrefix);
    return {.id = service.storageId(),
            .name = service.name(),
            .icon = isOwn ? service.icon().sliced(ownPrefix.size()).toLower() : service.icon(),
            .ownIcon = isOwn};
}

QString nameOf(const QString &application)
{
    const KService::Ptr service = KService::serviceByStorageId(application);
    return service ? service->name() : application;
}
} // namespace

QString FileOpener::typeOf(const FileEntry &file)
{
    return QMimeDatabase().mimeTypeForFile(file.url.toLocalFile()).name();
}

bool FileOpener::isProgram(const QString &type)
{
    static const QStringList programs{u"application/x-executable"_s,
                                      u"application/x-pie-executable"_s,
                                      u"application/x-sharedlib"_s,
                                      u"application/x-desktop"_s,
                                      u"application/vnd.appimage"_s,
                                      u"application/x-iso9660-appimage"_s,
                                      u"application/vnd.microsoft.portable-executable"_s,
                                      u"application/x-ms-dos-executable"_s,
                                      u"application/x-msdownload"_s,
                                      u"application/x-msi"_s,
                                      u"application/x-java-archive"_s,
                                      u"application/java-archive"_s,
                                      u"application/x-shellscript"_s};
    const QMimeType known = QMimeDatabase().mimeTypeForName(type);
    return std::ranges::any_of(
        programs, [&known, &type](const QString &program) { return type == program || known.inherits(program); });
}

void FileOpener::open(const QList<FileEntry> &files, QQuickWindow *from)
{
    QMap<QString, QList<QUrl>> groups;
    QList<FileEntry> unknown;
    for (const FileEntry &file : files) {
        if (!file.application.isEmpty()) {
            start(file.application, {}, from);
            continue;
        }
        if (file.broken) {
            Q_EMIT failed(tr("What “%1” points to is not there anymore").arg(file.name));
            continue;
        }
        QString type = typeOf(file);
        if (isProgram(type)) {
            type = QMimeDatabase().mimeTypeForName(type).inherits(plainText) ? plainText : QString();
        }
        const QString application = type.isEmpty() ? QString() : Orla::applicationsFor(type).value(0);
        if (application.isEmpty()) {
            unknown.append(file);
        } else {
            groups[application].append(file.url);
        }
    }
    for (const auto &[application, urls] : groups.asKeyValueRange()) {
        start(application, urls, from);
    }
    if (!unknown.isEmpty()) {
        Q_EMIT chooseFor(unknown);
    }
}

void FileOpener::openWith(const QList<FileEntry> &files, const QString &application, bool always, QQuickWindow *from)
{
    if (files.isEmpty()) {
        return;
    }
    const QString type = typeOf(files.constFirst());
    if (always && !isProgram(type) && !chooseApplication(type, application)) {
        Q_EMIT failed(tr("The change could not be saved"));
    }
    QList<QUrl> urls;
    std::ranges::transform(files, std::back_inserter(urls), &FileEntry::url);
    start(application, urls, from);
}

QList<FileApplication> FileOpener::applicationsFor(const FileEntry &file) const
{
    QList<FileApplication> result;
    const QStringList ids = Orla::applicationsFor(typeOf(file));
    for (const QString &id : ids) {
        if (const KService::Ptr service = KService::serviceByStorageId(id)) {
            result.append(describe(*service));
        }
    }
    return result;
}

QList<FileApplication> FileOpener::otherApplications(const FileEntry &file) const
{
    const QStringList known = Orla::applicationsFor(typeOf(file));
    QList<FileApplication> result;
    const KService::List services = KApplicationTrader::query([&known](const KService::Ptr &service) {
        static const QStringList places{u"%f"_s, u"%F"_s, u"%u"_s, u"%U"_s};
        return !service->noDisplay() && service->showInCurrentDesktop() && !known.contains(service->storageId()) &&
               std::ranges::any_of(places,
                                   [&service](const QString &place) { return service->exec().contains(place); });
    });
    std::ranges::transform(services, std::back_inserter(result),
                           [](const KService::Ptr &service) { return describe(*service); });
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::ranges::stable_sort(result, [&collator](const FileApplication &one, const FileApplication &other) {
        return collator.compare(one.name, other.name) < 0;
    });
    return result;
}

std::optional<LaunchProblem> FileOpener::launch(const QString &application, const QList<QUrl> &files,
                                                const QString &activationToken)
{
    const DesktopSettings settings(AppearanceSettings::openConfig());
    return openApplication({.application = application,
                            .activationToken = activationToken,
                            .files = files,
                            .terminal = settings.terminal()});
}

void FileOpener::start(const QString &application, const QList<QUrl> &files, QQuickWindow *from)
{
    whenActivationToken(from, application, this, [this, application, files](const QString &token) {
        const std::optional<LaunchProblem> problem = launch(application, files, token);
        if (!problem) {
            return;
        }
        Q_EMIT failed(
            (*problem == LaunchProblem::NoTerminal ? tr("%1 did not open: it needs a terminal") : tr("%1 did not open"))
                .arg(nameOf(application)));
    });
}
} // namespace Orla
