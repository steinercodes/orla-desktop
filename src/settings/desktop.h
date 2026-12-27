#pragma once

#include "stored_values.h"

#include <QMap>
#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

#include <functional>

namespace Orla
{
// Where the bar and the dock are and how they look. A style of the design is one of these with a name.
struct Arrangement {
    Q_GADGET
    QML_VALUE_TYPE(arrangement)
    Q_PROPERTY(QString barPosition MEMBER barPosition)
    Q_PROPERTY(QString barStyle MEMBER barStyle)
    Q_PROPERTY(QString dockPosition MEMBER dockPosition)
    Q_PROPERTY(QString dockStyle MEMBER dockStyle)
    Q_PROPERTY(QString dockAlignment MEMBER dockAlignment)
    Q_PROPERTY(bool dockLabels MEMBER dockLabels)
    Q_PROPERTY(bool dockHides MEMBER dockHides)
    Q_PROPERTY(bool dockMagnifies MEMBER dockMagnifies)
    Q_PROPERTY(int dockSize MEMBER dockSize)
    Q_PROPERTY(int gap MEMBER gap)
    Q_PROPERTY(QString buttonSide MEMBER buttonSide)
    Q_PROPERTY(QString buttonStyle MEMBER buttonStyle)
    Q_PROPERTY(QString titleAlignment MEMBER titleAlignment)
    Q_PROPERTY(bool desktopIcons MEMBER desktopIcons)

public:
    QString barPosition = QStringLiteral("top");      // Or "bottom", or "off": joined to the dock.
    QString barStyle = QStringLiteral("islands");     // Or "float" or "full".
    QString dockPosition = QStringLiteral("bottom");  // Or "top", "left" or "right".
    QString dockStyle = QStringLiteral("float");      // Or "edge".
    QString dockAlignment = QStringLiteral("center"); // Or "start" or "end".
    bool dockLabels = false;
    bool dockHides = false;
    bool dockMagnifies = true;
    int dockSize = 50; // 30 to 68 pixels.
    int gap = 8;       // Around windows, 0 to 24 pixels.
    QString buttonSide = QStringLiteral("right");
    QString buttonStyle = QStringLiteral("capsule"); // Or "flat" or "discs".
    QString titleAlignment = QStringLiteral("left"); // Or "center".
    bool desktopIcons = true;

    [[nodiscard]] bool hasVerticalDock() const;
    // The names of the windows need a horizontal dock.
    [[nodiscard]] bool showsWindowNames() const;
    bool operator==(const Arrangement &) const = default;

    // Every value that is missing or not valid becomes the default one, on its own.
    [[nodiscard]] static Arrangement read(const std::function<QString(const QString &name)> &text);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};

// An arrangement that the person saved with a name.
struct OwnStyle {
    Q_GADGET
    QML_VALUE_TYPE(ownStyle)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(Orla::Arrangement arrangement MEMBER arrangement)
    Q_PROPERTY(int windowRadius MEMBER windowRadius)

public:
    static constexpr int longestName = 24;

    QString name{};
    Arrangement arrangement{};
    int windowRadius = 16;

    bool operator==(const OwnStyle &) const = default;
    [[nodiscard]] bool isValid() const;
};

// The preferences of the shell, with the defaults of dados/padroes.json. Only the pins and the favorites have other
// names there.
struct Desktop {
    Arrangement arrangement{};
    // Ids of desktop entries, or the places "browser" and "terminal".
    QStringList pins{QStringLiteral("org.orla.Files.desktop"),
                     QStringLiteral("browser"),
                     QStringLiteral("org.orla.Notes.desktop"),
                     QStringLiteral("org.orla.Gallery.desktop"),
                     QStringLiteral("org.orla.Player.desktop"),
                     QStringLiteral("org.orla.Calendar.desktop"),
                     QStringLiteral("terminal"),
                     QStringLiteral("org.orla.Settings.desktop")};
    QStringList favorites{QStringLiteral("org.orla.Files.desktop"), QStringLiteral("org.orla.Notes.desktop"),
                          QStringLiteral("org.orla.Player.desktop"), QStringLiteral("org.orla.Calendar.desktop")};
    QString wallpaper = QStringLiteral("orla");
    QString wallpaperFit = QStringLiteral("cover"); // Or "contain", "center" or "tile".
    int wallpaperBlur = 0;                          // 0 to 40 pixels.
    int wallpaperDim = 0;                           // 0 to 70 percent.
    int wallpaperMinutes = 0;                       // Until the next one: 0 (never), 1, 15 or 60.
    bool wallpaperPerDesktop = false;
    QMap<QString, QString> desktopWallpapers{}; // By the id that KWin gives to each desktop.
    QList<OwnStyle> ownStyles{};
    QString terminal{}; // The id of its desktop entry. Empty for the one that Orla proposes.
    bool barMenus = true;
    bool barDate = true;
    bool barDesktops = true;
    QString iconSize = QStringLiteral("m"); // Of the desktop: "s", "m" or "l".
    bool iconsAligned = true;               // Only in whole cells.
    bool clock = true;                      // The one on the desktop.
    bool agenda = true;                     // What comes next, below it.
    bool performance = true;                // How much of the computer is in use, below them.
    bool media = true;                      // What is playing, the last one, while something is.
    bool seconds = false;
    bool hours24 = true;
    int weekStart = 0;            // Sunday, or 1 for Monday.
    bool windowsSnap = true;      // To the edges of the screen, when they are dragged there.
    bool windowsSuggest = true;   // After a window took a part of the screen, the ones for the rest.
    bool windowsMaximize = false; // When they open.
    bool welcomed = false;        // The welcome was seen or skipped.

    bool operator==(const Desktop &) const = default;

    // Every value that is missing or not valid becomes the default one, on its own.
    [[nodiscard]] static Desktop read(const KConfigGroup &group);
    [[nodiscard]] Entries entries() const;
    [[nodiscard]] bool isValid() const;
};
} // namespace Orla
