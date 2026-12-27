#include "desktop_settings.h"

#include "appearance_settings.h"
#include "own_wallpaper.h"
#include "styles.h"

#include <QFileInfo>
#include <QLoggingCategory>
#include <QQmlEngine>

#include <algorithm>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcSettings)

namespace Orla
{
namespace
{
QStringList withMember(QStringList list, const QString &member, bool present)
{
    list.removeAll(member);
    if (present) {
        list.append(member);
    }
    return list;
}
} // namespace

DesktopSettings::DesktopSettings(const KSharedConfig::Ptr &config, QObject *parent)
    : QObject(parent), m_desktop(config, u"Desktop"_s), m_appearance(config, u"Appearance"_s),
      m_watcher(KConfigWatcher::create(config))
{
    connect(m_watcher.data(), &KConfigWatcher::configChanged, this, [this](const KConfigGroup &group) {
        const bool desktopChanged = group.name() == m_desktop.name() && m_desktop.reload();
        const bool appearanceChanged = group.name() == m_appearance.name() && m_appearance.reload();
        if (desktopChanged || appearanceChanged) {
            Q_EMIT changed();
        }
    });
}

DesktopSettings *DesktopSettings::create(QQmlEngine *engine, QJSEngine *)
{
    return new DesktopSettings(AppearanceSettings::openConfig(), engine);
}

QString DesktopSettings::style() const
{
    const auto all = styles();
    const auto found = std::ranges::find_if(all, [this](const Style &style) {
        return style.arrangement == desktop().arrangement && style.windowRadius == m_appearance.values().windowRadius;
    });
    return found == all.end() ? QString() : found->id;
}

QString DesktopSettings::ownStyle() const
{
    if (!style().isEmpty()) {
        return {};
    }
    const QList<OwnStyle> &all = desktop().ownStyles;
    const auto found = std::ranges::find_if(all, [this](const OwnStyle &style) {
        return style.arrangement == desktop().arrangement && style.windowRadius == m_appearance.values().windowRadius;
    });
    return found == all.end() ? QString() : found->name;
}

QVariantMap DesktopSettings::desktopWallpapers() const
{
    QVariantMap result;
    for (const auto &[desktopId, wallpaper] : desktop().desktopWallpapers.asKeyValueRange()) {
        result.insert(desktopId, wallpaper);
    }
    return result;
}

void DesktopSettings::useStyle(const QString &id)
{
    if (const Style *style = findStyle(id)) {
        use(style->arrangement, style->windowRadius);
    } else {
        qCWarning(lcSettings) << "There is no style" << id;
    }
}

void DesktopSettings::useOwnStyle(const QString &name)
{
    const QList<OwnStyle> all = desktop().ownStyles;
    if (const auto style = std::ranges::find(all, name, &OwnStyle::name); style != all.end()) {
        use(style->arrangement, style->windowRadius);
    }
}

void DesktopSettings::use(const Arrangement &arrangement, int windowRadius)
{
    Appearance appearance = m_appearance.values();
    appearance.windowRadius = windowRadius;
    Desktop next = desktop();
    next.arrangement = arrangement;
    finish(m_appearance.save(appearance) && m_desktop.save(next));
}

bool DesktopSettings::saveStyle(const QString &name)
{
    const OwnStyle style{.name = name.trimmed(),
                         .arrangement = desktop().arrangement,
                         .windowRadius = m_appearance.values().windowRadius};
    if (!style.isValid()) {
        return false;
    }
    QList<OwnStyle> all = desktop().ownStyles;
    all.removeIf([&style](const OwnStyle &other) { return other.name == style.name; });
    all.append(style);
    change(&Desktop::ownStyles, all);
    return desktop().ownStyles == all;
}

void DesktopSettings::removeStyle(const QString &name)
{
    QList<OwnStyle> all = desktop().ownStyles;
    all.removeIf([&name](const OwnStyle &style) { return style.name == name; });
    change(&Desktop::ownStyles, all);
}

void DesktopSettings::setDesktopWallpaper(const QString &desktopId, const QString &wallpaper)
{
    QMap<QString, QString> all = desktop().desktopWallpapers;
    all.remove(desktopId);
    if (!wallpaper.isEmpty()) {
        all.insert(desktopId, wallpaper);
    }
    change(&Desktop::desktopWallpapers, all);
}

QUrl DesktopSettings::ownWallpaper(const QString &id)
{
    const QString file = isOwnWallpaper(id) ? ownWallpaperFile(id) : QString();
    return !file.isEmpty() && QFileInfo(file).isFile() ? QUrl::fromLocalFile(file) : QUrl();
}

void DesktopSettings::setPinned(const QString &application, bool pinned)
{
    if (pinned != desktop().pins.contains(application)) {
        change(&Desktop::pins, withMember(desktop().pins, application, pinned));
    }
}

void DesktopSettings::setFavorite(const QString &application, bool favorite)
{
    if (favorite != desktop().favorites.contains(application)) {
        change(&Desktop::favorites, withMember(desktop().favorites, application, favorite));
    }
}

void DesktopSettings::finish(bool saved)
{
    const bool desktopChanged = m_desktop.reload();
    const bool appearanceChanged = m_appearance.reload();
    if (desktopChanged || appearanceChanged) {
        Q_EMIT changed();
    }
    if (!saved) {
        qCWarning(lcSettings) << "The preferences of the desktop were not saved";
        Q_EMIT saveFailed();
    }
}
} // namespace Orla
