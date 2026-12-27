#include "choices.h"

#include "app_identity.h"
#include "notice_text.h"

#include <KService>

#include <QGuiApplication>
#include <QScreen>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int longestName = 200;

QString sizeOf(const WindowInfo &window)
{
    return u"%1 × %2"_s.arg(window.geometry.width()).arg(window.geometry.height());
}
} // namespace

Choices::Choices(const Workspace &workspace, const AppCatalog &catalog, QObject *parent)
    : QObject(parent), m_workspace(workspace), m_catalog(catalog)
{
    connect(&workspace, &Workspace::changed, this, &Choices::readWindows);
    connect(&catalog, &AppCatalog::changed, this, &Choices::readWindows);
    readWindows();
}

std::optional<Choice> Choices::find(const QString &id, ChoiceKinds kinds) const
{
    for (const auto *model : {&m_monitors, &m_windows}) {
        const auto found = std::ranges::find(model->items(), id, &Choice::id);
        if (found != model->items().cend() && kinds.testFlag(found->kind)) {
            return *found;
        }
    }
    return std::nullopt;
}

std::optional<Choice> Choices::application(const QString &id) const
{
    if (const Application *known = m_catalog.find(id + ".desktop"_L1)) {
        return Choice{.id = id,
                      .kind = ChoiceKind::Application,
                      .name = known->name,
                      .icon = known->icon,
                      .ownIcon = known->ownIcon};
    }
    // Some of them only open files, and are not in the menu.
    if (const KService::Ptr hidden = KService::serviceByDesktopName(id); hidden && hidden->isApplication()) {
        return Choice{.id = id,
                      .kind = ChoiceKind::Application,
                      .name = plainNoticeLine(hidden->name(), longestName),
                      .icon = hidden->icon()};
    }
    return std::nullopt;
}

bool Choices::isInMenu(const QString &id) const
{
    return m_catalog.find(id + ".desktop"_L1) != nullptr;
}

QString Choices::nameOf(const QString &application) const
{
    if (application.isEmpty()) {
        return tr("An unidentified application");
    }
    const auto known = this->application(application);
    return known ? known->name : plainNoticeLine(application, longestName);
}

QString Choices::place() const
{
    const QList<WindowInfo> windows = m_workspace.windows();
    const auto active = std::ranges::find_if(windows, &WindowInfo::active);
    const QScreen *screen = active != windows.cend() ? QGuiApplication::screenAt(active->geometry.center()) : nullptr;
    screen = screen ? screen : QGuiApplication::primaryScreen();
    return screen ? screen->name() : QString();
}

void Choices::readWindows()
{
    const QList<WindowInfo> windows = m_workspace.windows();
    const QList<DesktopInfo> desktops = m_workspace.desktops();
    QList<Choice> next;
    for (const WindowInfo &window : windows) {
        const Application *known = applicationOfWindow(m_catalog.applications(), window.application);
        const QString application = known ? known->name : plainNoticeLine(window.application, longestName);
        const QString title = plainNoticeLine(window.title, longestName);
        next.append({.id = window.id,
                     .kind = ChoiceKind::Window,
                     .name = title.isEmpty() ? application : title,
                     .detail = title.isEmpty() || title == application ? QString() : application,
                     .icon = known ? known->icon : QString(),
                     .ownIcon = known && known->ownIcon});
    }
    const auto describe = [&windows, &desktops](qsizetype index) {
        const WindowInfo &window = windows.at(index);
        const auto desktop = std::ranges::find_if(
            desktops, [&window](const DesktopInfo &one) { return !window.desktops.isEmpty() && window.isOn(one.id); });
        return desktop == desktops.cend() ? sizeOf(window) : tr("%1, %2").arg(sizeOf(window), desktop->name);
    };
    // The person could not tell these apart, and would show the wrong one.
    QList<Choice> told = next;
    for (qsizetype i = 0; i < next.size(); ++i) {
        const bool isAlone = std::ranges::count_if(next, [&one = next.at(i)](const Choice &other) {
                                 return other.name == one.name && other.detail == one.detail;
                             }) == 1;
        if (!isAlone) {
            told[i].detail = describe(i);
        }
    }
    m_windows.setItems(told);
}
} // namespace Orla
