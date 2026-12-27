#include "program_list.h"

#include "app_identity.h"
#include "default_applications.h"
#include "desktop_settings.h"
#include "icon_provider.h"

#include <KWaylandExtras>

#include <QFuture>
#include <QQmlEngine>

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
ProgramList::ProgramList(DesktopSettings &settings, Autostart autostart, QObject *parent)
    : QObject(parent), m_settings(settings), m_autostart(std::move(autostart))
{
    m_catalog.setTerminal(m_settings.terminal());
    connect(&m_catalog, &AppCatalog::changed, this, [this] {
        IconProvider::lookAgain();
        update();
    });
    connect(&m_settings, &DesktopSettings::changed, this, [this] { m_catalog.setTerminal(m_settings.terminal()); });
    m_atStart = m_autostart.applications();
    update();
}

ProgramList *ProgramList::create(QQmlEngine *engine, QJSEngine *)
{
    auto *settings = engine->singletonInstance<DesktopSettings *>("Orla.Settings", "Desktop");
    return settings ? new ProgramList(*settings, Autostart(), engine) : nullptr;
}

bool ProgramList::isInOrla()
{
    return !ownChoicesFile().isEmpty();
}

Program ProgramList::find(const QString &entry, const QString &name) const
{
    const Application *known = applicationNamed(m_catalog.applications(), entry, name);
    return known ? describe(*known) : Program();
}

Program ProgramList::describe(const Application &application) const
{
    const QString id = application.id == browser()    ? u"browser"_s
                       : application.id == terminal() ? u"terminal"_s
                                                      : application.id;
    return {.id = id,
            .application = application.id,
            .name = application.name,
            .description = application.description,
            .icon = application.icon,
            .ownIcon = application.ownIcon};
}

void ProgramList::update()
{
    QList<Program> list;
    std::ranges::transform(m_catalog.applications(), std::back_inserter(list),
                           [this](const Application &application) { return describe(application); });
    const QStringList pins = m_settings.pins();
    const auto place = [&pins](const Program &program) {
        const qsizetype index = pins.indexOf(program.id);
        return index < 0 ? pins.size() : index;
    };
    std::ranges::stable_sort(list, std::less(), place);
    m_list = std::move(list);
    Q_EMIT changed();
}

QList<Program> ProgramList::among(const QStringList &applications, const QString &chosen) const
{
    QList<Program> result;
    std::ranges::copy_if(m_list, std::back_inserter(result), [&](const Program &program) {
        return program.application == chosen || applications.contains(program.application);
    });
    return result;
}

QList<Program> ProgramList::browsers() const
{
    return among(installedBrowsers(), browser());
}

QList<Program> ProgramList::terminals() const
{
    return among(installedTerminals(), terminal());
}

void ProgramList::setBrowser(const QString &application)
{
    if (application == browser()) {
        return;
    }
    if (chooseBrowser(application)) {
        m_catalog.refresh();
    } else {
        Q_EMIT failed(tr("The change could not be saved"));
    }
}

void ProgramList::setTerminal(const QString &application)
{
    if (application != terminal()) {
        m_settings.setTerminal(application);
    }
}

void ProgramList::setAtStart(const QString &application, bool opens)
{
    if (opens ? !m_autostart.add(m_catalog, application) : !m_autostart.remove(application)) {
        Q_EMIT failed(tr("The change could not be saved"));
        return;
    }
    m_atStart = m_autostart.applications();
    Q_EMIT atStartChanged();
}

void ProgramList::open(const QString &application, QQuickWindow *from)
{
    start(application, {}, from);
}

void ProgramList::openAddress(const QString &address, QQuickWindow *from)
{
    if (browser().isEmpty()) {
        Q_EMIT failed(tr("No browser is installed"));
        return;
    }
    start(browser(), {address}, from);
}

void ProgramList::openFolder(const QString &folder, QQuickWindow *from)
{
    const QString viewer = folderViewer();
    if (viewer.isEmpty()) {
        Q_EMIT failed(tr("No application to see the files is installed"));
        return;
    }
    start(viewer, {folder}, from);
}

void ProgramList::start(const QString &application, const QStringList &arguments, QQuickWindow *from)
{
    const auto start = [this, application, arguments](const QString &token) {
        if (m_catalog.launch(application, token, arguments)) {
            const Application *known = m_catalog.find(application);
            Q_EMIT failed(tr("%1 did not open").arg(known ? known->name : application));
        }
    };
    if (!from) {
        start({});
        return;
    }
    // With the token, the compositor lets the new window take the focus.
    KWaylandExtras::xdgActivationToken(from, application).then(this, start).onCanceled(this, [start] { start({}); });
}
} // namespace Orla
