#include "desktop.h"

#include "appearance.h"
#include "own_wallpaper.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr Range dockSizeRange{30, 68};
constexpr Range gapRange{0, 24};
constexpr Range blurRange{0, 40};
constexpr Range dimRange{0, 70};
constexpr Range weekStartRange{0, 1};
constexpr qsizetype mostStyles = 32;
constexpr qsizetype longestList = 64;
constexpr qsizetype longestId = 255;

// What each text may be.
struct Choices {
    QStringList barPositions{u"top"_s, u"bottom"_s, u"off"_s};
    QStringList barStyles{u"islands"_s, u"float"_s, u"full"_s};
    QStringList dockPositions{u"bottom"_s, u"top"_s, u"left"_s, u"right"_s};
    QStringList dockStyles{u"float"_s, u"edge"_s};
    QStringList alignments{u"start"_s, u"center"_s, u"end"_s};
    QStringList buttonSides{u"left"_s, u"right"_s};
    QStringList buttonStyles{u"capsule"_s, u"flat"_s, u"discs"_s};
    QStringList titleAlignments{u"left"_s, u"center"_s};
    QStringList wallpapers{u"orla"_s, u"dunas"_s, u"serra"_s, u"corrente"_s, u"salinas"_s};
    QStringList fits{u"cover"_s, u"contain"_s, u"center"_s, u"tile"_s};
    QStringList iconSizes{u"s"_s, u"m"_s, u"l"_s};
    QStringList minutes{u"0"_s, u"1"_s, u"15"_s, u"60"_s};
};
const Choices &choices()
{
    static const Choices all;
    return all;
}

// The name of a file, as "wine-Programs-Tool (x64)-Tool.desktop". Without commas, the list needs no other rules.
bool isApplicationId(const QString &text)
{
    return !text.isEmpty() && text.size() <= longestId && std::ranges::none_of(text, [](QChar character) {
        return character == u',' || character == u'/' || !character.isPrint();
    });
}

// Of KWin.
bool isDesktopId(const QString &text)
{
    return !text.isEmpty() && text.size() <= longestId && std::ranges::all_of(text, [](QChar character) {
        return character.isLetterOrNumber() || "._-+@ "_L1.contains(character);
    });
}

bool isIdList(const QStringList &ids)
{
    return ids.size() <= longestList && std::ranges::all_of(ids, isApplicationId) &&
           QSet<QString>(ids.begin(), ids.end()).size() == ids.size();
}

std::optional<QStringList> parseIds(const QString &text)
{
    if (text.isNull()) {
        return std::nullopt;
    }
    const QStringList ids = text.split(u',', Qt::SkipEmptyParts);
    return isIdList(ids) ? std::optional(ids) : std::nullopt;
}

// One of the design, or a picture of the person.
bool isWallpaper(const QString &name)
{
    return choices().wallpapers.contains(name) || isOwnWallpaper(name);
}

bool areDesktopWallpapers(const QMap<QString, QString> &wallpapers)
{
    return wallpapers.size() <= longestList && std::ranges::all_of(wallpapers.keys(), isDesktopId) &&
           std::ranges::all_of(wallpapers, isWallpaper);
}

// "desktop:wallpaper,desktop:wallpaper".
std::optional<QMap<QString, QString>> parseDesktopWallpapers(const QString &text)
{
    QMap<QString, QString> result;
    const QStringList pairs = text.split(u',', Qt::SkipEmptyParts);
    for (const QString &pair : pairs) {
        const qsizetype middle = pair.indexOf(u':');
        if (middle < 0 || result.contains(pair.first(middle))) {
            return std::nullopt;
        }
        result.insert(pair.first(middle), pair.sliced(middle + 1));
    }
    return areDesktopWallpapers(result) ? std::optional(result) : std::nullopt;
}

QString written(const QMap<QString, QString> &wallpapers)
{
    QStringList pairs;
    for (const auto &[desktop, wallpaper] : wallpapers.asKeyValueRange()) {
        pairs.append(desktop + u':' + wallpaper);
    }
    return pairs.join(u',');
}

bool areOwnStyles(const QList<OwnStyle> &styles)
{
    QSet<QString> names;
    std::ranges::for_each(styles, [&names](const OwnStyle &style) { names.insert(style.name); });
    return styles.size() <= mostStyles && names.size() == styles.size() &&
           std::ranges::all_of(styles, &OwnStyle::isValid);
}

// A list of objects with the names of Arrangement::entries(). A damaged one is skipped, and the others stay.
QList<OwnStyle> parseOwnStyles(const QString &text)
{
    QList<OwnStyle> result;
    const QJsonArray all = QJsonDocument::fromJson(text.toUtf8()).array();
    for (const auto &value : all) {
        const QJsonObject object = value.toObject();
        OwnStyle style{.name = object["Name"_L1].toString(),
                       .arrangement =
                           Arrangement::read([&object](const QString &name) { return object[name].toString(); })};
        style.windowRadius =
            parseInt(object["WindowRadius"_L1].toString(), Appearance::windowRadiusRange).value_or(style.windowRadius);
        if (style.isValid() && !std::ranges::contains(result, style.name, &OwnStyle::name) &&
            result.size() < mostStyles) {
            result.append(style);
        }
    }
    return result;
}

QString written(const QList<OwnStyle> &styles)
{
    QJsonArray all;
    for (const OwnStyle &style : styles) {
        QJsonObject object{{"Name"_L1, style.name}, {"WindowRadius"_L1, QString::number(style.windowRadius)}};
        const Entries entries = style.arrangement.entries();
        for (const auto &[name, text] : entries) {
            object.insert(name, text);
        }
        all.append(object);
    }
    return all.isEmpty() ? QString() : QString::fromUtf8(QJsonDocument(all).toJson(QJsonDocument::Compact));
}
} // namespace

Arrangement Arrangement::read(const std::function<QString(const QString &name)> &text)
{
    Arrangement result;
    const auto choose = [&text](QString &value, const QString &name, const QStringList &allowed) {
        value = parseChoice(text(name), allowed).value_or(value);
    };
    const auto decide = [&text](bool &value, const QString &name) { value = parseBool(text(name)).value_or(value); };
    choose(result.barPosition, u"BarPosition"_s, choices().barPositions);
    choose(result.barStyle, u"BarStyle"_s, choices().barStyles);
    choose(result.dockPosition, u"DockPosition"_s, choices().dockPositions);
    choose(result.dockStyle, u"DockStyle"_s, choices().dockStyles);
    choose(result.dockAlignment, u"DockAlignment"_s, choices().alignments);
    decide(result.dockLabels, u"DockLabels"_s);
    decide(result.dockHides, u"DockHides"_s);
    decide(result.dockMagnifies, u"DockMagnifies"_s);
    result.dockSize = parseInt(text(u"DockSize"_s), dockSizeRange).value_or(result.dockSize);
    result.gap = parseInt(text(u"Gap"_s), gapRange).value_or(result.gap);
    choose(result.buttonSide, u"ButtonSide"_s, choices().buttonSides);
    choose(result.buttonStyle, u"ButtonStyle"_s, choices().buttonStyles);
    choose(result.titleAlignment, u"TitleAlignment"_s, choices().titleAlignments);
    decide(result.desktopIcons, u"DesktopIcons"_s);
    return result;
}

Entries Arrangement::entries() const
{
    return {
        {u"BarPosition"_s, barPosition},
        {u"BarStyle"_s, barStyle},
        {u"DockPosition"_s, dockPosition},
        {u"DockStyle"_s, dockStyle},
        {u"DockAlignment"_s, dockAlignment},
        {u"DockLabels"_s, boolText(dockLabels)},
        {u"DockHides"_s, boolText(dockHides)},
        {u"DockMagnifies"_s, boolText(dockMagnifies)},
        {u"DockSize"_s, QString::number(dockSize)},
        {u"Gap"_s, QString::number(gap)},
        {u"ButtonSide"_s, buttonSide},
        {u"ButtonStyle"_s, buttonStyle},
        {u"TitleAlignment"_s, titleAlignment},
        {u"DesktopIcons"_s, boolText(desktopIcons)},
    };
}

bool Arrangement::hasVerticalDock() const
{
    return dockPosition == "left"_L1 || dockPosition == "right"_L1;
}

bool Arrangement::showsWindowNames() const
{
    return dockLabels && !hasVerticalDock();
}

bool Arrangement::isValid() const
{
    return choices().barPositions.contains(barPosition) && choices().barStyles.contains(barStyle) &&
           choices().dockPositions.contains(dockPosition) && choices().dockStyles.contains(dockStyle) &&
           choices().alignments.contains(dockAlignment) && dockSizeRange.contains(dockSize) && gapRange.contains(gap) &&
           choices().buttonSides.contains(buttonSide) && choices().buttonStyles.contains(buttonStyle) &&
           choices().titleAlignments.contains(titleAlignment);
}

bool OwnStyle::isValid() const
{
    return !name.isEmpty() && name.size() <= longestName && name == name.trimmed() &&
           std::ranges::all_of(name, [](QChar character) { return character.isPrint(); }) && arrangement.isValid() &&
           Appearance::windowRadiusRange.contains(windowRadius);
}

Desktop Desktop::read(const KConfigGroup &group)
{
    const auto text = [&group](const QString &name) { return group.readEntry(name, QString()); };
    const auto decide = [&text](bool &value, const QString &name) { value = parseBool(text(name)).value_or(value); };
    Desktop result;
    result.arrangement = Arrangement::read(text);
    result.pins = parseIds(text(u"Pins"_s)).value_or(result.pins);
    result.favorites = parseIds(text(u"Favorites"_s)).value_or(result.favorites);
    if (const QString wallpaper = text(u"Wallpaper"_s); isWallpaper(wallpaper)) {
        result.wallpaper = wallpaper;
    }
    result.wallpaperFit = parseChoice(text(u"WallpaperFit"_s), choices().fits).value_or(result.wallpaperFit);
    result.wallpaperBlur = parseInt(text(u"WallpaperBlur"_s), blurRange).value_or(result.wallpaperBlur);
    result.wallpaperDim = parseInt(text(u"WallpaperDim"_s), dimRange).value_or(result.wallpaperDim);
    result.wallpaperMinutes = parseChoice(text(u"WallpaperMinutes"_s), choices().minutes).value_or(u"0"_s).toInt();
    decide(result.wallpaperPerDesktop, u"WallpaperPerDesktop"_s);
    result.desktopWallpapers = parseDesktopWallpapers(text(u"DesktopWallpapers"_s)).value_or(result.desktopWallpapers);
    result.ownStyles = parseOwnStyles(text(u"OwnStyles"_s));
    if (const QString terminal = text(u"Terminal"_s); isApplicationId(terminal)) {
        result.terminal = terminal;
    }
    decide(result.barMenus, u"BarMenus"_s);
    decide(result.barDate, u"BarDate"_s);
    decide(result.barDesktops, u"BarDesktops"_s);
    result.iconSize = parseChoice(text(u"IconSize"_s), choices().iconSizes).value_or(result.iconSize);
    decide(result.iconsAligned, u"IconsAligned"_s);
    decide(result.clock, u"Clock"_s);
    decide(result.agenda, u"Agenda"_s);
    decide(result.performance, u"Performance"_s);
    decide(result.media, u"Media"_s);
    result.weekStart = parseInt(text(u"WeekStart"_s), weekStartRange).value_or(result.weekStart);
    decide(result.seconds, u"Seconds"_s);
    decide(result.hours24, u"Hours24"_s);
    decide(result.windowsSnap, u"WindowsSnap"_s);
    decide(result.windowsSuggest, u"WindowsSuggest"_s);
    decide(result.windowsMaximize, u"WindowsMaximize"_s);
    decide(result.welcomed, u"Welcomed"_s);
    return result;
}

Entries Desktop::entries() const
{
    return arrangement.entries() + Entries{
                                       {u"Pins"_s, pins.join(u',')},
                                       {u"Favorites"_s, favorites.join(u',')},
                                       {u"Wallpaper"_s, wallpaper},
                                       {u"WallpaperFit"_s, wallpaperFit},
                                       {u"WallpaperBlur"_s, QString::number(wallpaperBlur)},
                                       {u"WallpaperDim"_s, QString::number(wallpaperDim)},
                                       {u"WallpaperMinutes"_s, QString::number(wallpaperMinutes)},
                                       {u"WallpaperPerDesktop"_s, boolText(wallpaperPerDesktop)},
                                       {u"DesktopWallpapers"_s, written(desktopWallpapers)},
                                       {u"OwnStyles"_s, written(ownStyles)},
                                       {u"Terminal"_s, terminal},
                                       {u"BarMenus"_s, boolText(barMenus)},
                                       {u"BarDate"_s, boolText(barDate)},
                                       {u"BarDesktops"_s, boolText(barDesktops)},
                                       {u"IconSize"_s, iconSize},
                                       {u"IconsAligned"_s, boolText(iconsAligned)},
                                       {u"Clock"_s, boolText(clock)},
                                       {u"Agenda"_s, boolText(agenda)},
                                       {u"Performance"_s, boolText(performance)},
                                       {u"Media"_s, boolText(media)},
                                       {u"WeekStart"_s, QString::number(weekStart)},
                                       {u"Seconds"_s, boolText(seconds)},
                                       {u"Hours24"_s, boolText(hours24)},
                                       {u"WindowsSnap"_s, boolText(windowsSnap)},
                                       {u"WindowsSuggest"_s, boolText(windowsSuggest)},
                                       {u"WindowsMaximize"_s, boolText(windowsMaximize)},
                                       {u"Welcomed"_s, boolText(welcomed)},
                                   };
}

bool Desktop::isValid() const
{
    return arrangement.isValid() && isIdList(pins) && isIdList(favorites) && isWallpaper(wallpaper) &&
           choices().fits.contains(wallpaperFit) && blurRange.contains(wallpaperBlur) &&
           dimRange.contains(wallpaperDim) && choices().minutes.contains(QString::number(wallpaperMinutes)) &&
           areDesktopWallpapers(desktopWallpapers) && areOwnStyles(ownStyles) && weekStartRange.contains(weekStart) &&
           choices().iconSizes.contains(iconSize) && (terminal.isEmpty() || isApplicationId(terminal));
}
} // namespace Orla
