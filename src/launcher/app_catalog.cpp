#include "app_catalog.h"

#include "app_search.h"
#include "default_applications.h"
#include "open_application.h"

#include <KApplicationTrader>
#include <KService>
#include <KShell>
#include <KSycoca>

#include <QDir>
#include <QDirListing>
#include <QFileInfo>
#include <QStandardPaths>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// Of the applications of Orla, whose icons come with the interface: org.orla.Settings has design/img/settings.svg.
constexpr auto ownPrefix = "org.orla."_L1;

// The programs that open others: they say nothing about which one it is.
QString programOf(const QString &command)
{
    static const QSet<QString> runners{u"env"_s,  u"flatpak"_s, u"snap"_s,   u"sh"_s,      u"bash"_s,    u"java"_s,
                                       u"wine"_s, u"steam"_s,   u"python"_s, u"python3"_s, u"electron"_s};
    const QString name = KShell::splitArgs(command).value(0).section(u'/', -1);
    return runners.contains(name) ? QString() : name;
}

Application describe(const KService &service)
{
    return {
        .id = service.storageId(),
        .name = service.name(),
        .description = service.comment(),
        .otherNames = QStringList{service.genericName(), service.untranslatedName()} + service.keywords(),
        .icon = service.icon(),
        .windowClass = service.property<QString>(u"StartupWMClass"_s),
        .program = programOf(service.exec()),
        .oneWindow = service.property<bool>(u"SingleMainWindow"_s) || service.property<bool>(u"X-GNOME-SingleWindow"_s),
    };
}
} // namespace

AppCatalog::AppCatalog(QObject *parent) : QObject(parent)
{
    connect(KSycoca::self(), &KSycoca::databaseChanged, this, &AppCatalog::read);
    // A package changes many files, one after the other. KSycoca itself waits 1.5 s between two looks at the
    // directories.
    m_settled.setSingleShot(true);
    m_settled.setInterval(std::chrono::seconds(2));
    connect(&m_directories, &QFileSystemWatcher::directoryChanged, &m_settled, qOverload<>(&QTimer::start));
    connect(&m_settled, &QTimer::timeout, this, &AppCatalog::refresh);
    // Where the choice of the browser is. Other preferences change there too, and much more often.
    m_choices.addPath(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation));
    m_chosen.setSingleShot(true);
    m_chosen.setInterval(std::chrono::milliseconds(150));
    connect(&m_choices, &QFileSystemWatcher::directoryChanged, &m_chosen, qOverload<>(&QTimer::start));
    connect(&m_chosen, &QTimer::timeout, this, [this] {
        if (proposedBrowser() != m_browser) {
            read();
        }
    });
    refresh();
}

void AppCatalog::refresh()
{
    KSycoca::self()->ensureCacheValid();
    watchDirectories();
    read();
}

void AppCatalog::watchDirectories()
{
    QStringList wanted;
    const QStringList roots = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    for (const QString &root : roots) {
        if (!QFileInfo::exists(root)) {
            // A new account gets it with the first application of its own.
            QDir parent = QFileInfo(root).dir();
            while (!parent.exists() && parent.cdUp()) {
            }
            wanted.append(parent.absolutePath());
            continue;
        }
        wanted.append(root);
        for (const auto &entry :
             QDirListing(root, QDirListing::IteratorFlag::DirsOnly | QDirListing::IteratorFlag::Recursive)) {
            wanted.append(entry.filePath());
        }
    }
    const QStringList known = m_directories.directories();
    for (const QString &directory : std::as_const(wanted)) {
        if (!known.contains(directory)) {
            m_directories.addPath(directory);
        }
    }
}

const Application *AppCatalog::find(const QString &id) const
{
    const auto found =
        std::ranges::find_if(m_applications, [&id](const Application &application) { return application.id == id; });
    return found == m_applications.end() ? nullptr : &*found;
}

void AppCatalog::setTerminal(const QString &id)
{
    if (id != m_chosenTerminal) {
        m_chosenTerminal = id;
        read();
    }
}

void AppCatalog::read()
{
    m_browser = proposedBrowser();
    m_terminal = proposedTerminal(m_chosenTerminal);
    Applications applications;
    const KService::List services = KApplicationTrader::query([this](const KService::Ptr &service) {
        return service->storageId() == m_browser || (!service->noDisplay() && service->showInCurrentDesktop());
    });
    applications.reserve(services.size());
    for (const KService::Ptr &service : services) {
        Application application = describe(*service);
        const bool browser = application.id == m_browser;
        if (browser || application.id == m_terminal) {
            application.otherNames.append(browser ? tr("Browser") : tr("Terminal"));
            application.icon = browser ? u"browser"_s : u"terminal"_s;
            application.ownIcon = true;
        } else if (application.icon.startsWith(ownPrefix)) {
            application.icon = application.icon.sliced(ownPrefix.size()).toLower();
            application.ownIcon = true;
        }
        applications.append(application);
    }
    sortApplications(applications);
    if (applications != m_applications) {
        m_applications = applications;
        Q_EMIT changed();
    }
}

std::optional<LaunchProblem> AppCatalog::launch(const QString &id, const QString &activationToken,
                                                const QStringList &arguments) const
{
    return openApplication(
        {.application = id, .activationToken = activationToken, .arguments = arguments, .terminal = m_terminal});
}
} // namespace Orla
