#pragma once

#include "appearance.h"
#include "desktop.h"

#include <QObject>
#include <QUrl>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The stored preferences of the shell. As with the appearance, a change saved by one program reaches the others.
class DesktopSettings : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Desktop)
    QML_SINGLETON

    Q_PROPERTY(Orla::Arrangement arrangement READ arrangement WRITE setArrangement NOTIFY changed)
    // The id of the style of the design in use, or empty.
    Q_PROPERTY(QString style READ style WRITE useStyle NOTIFY changed)
    Q_PROPERTY(QList<Orla::OwnStyle> ownStyles READ ownStyles NOTIFY changed)
    // The name of the one in use, or empty.
    Q_PROPERTY(QString ownStyle READ ownStyle WRITE useOwnStyle NOTIFY changed)
    Q_PROPERTY(QStringList pins READ pins WRITE setPins NOTIFY changed)
    Q_PROPERTY(QStringList favorites READ favorites NOTIFY changed)
    Q_PROPERTY(QString wallpaper READ wallpaper WRITE setWallpaper NOTIFY changed)
    Q_PROPERTY(QString wallpaperFit READ wallpaperFit WRITE setWallpaperFit NOTIFY changed)
    Q_PROPERTY(int wallpaperBlur READ wallpaperBlur WRITE setWallpaperBlur NOTIFY changed)
    Q_PROPERTY(int wallpaperDim READ wallpaperDim WRITE setWallpaperDim NOTIFY changed)
    Q_PROPERTY(int wallpaperMinutes READ wallpaperMinutes WRITE setWallpaperMinutes NOTIFY changed)
    Q_PROPERTY(bool wallpaperPerDesktop READ wallpaperPerDesktop WRITE setWallpaperPerDesktop NOTIFY changed)
    // By the id of the desktop. A desktop without one has "wallpaper".
    Q_PROPERTY(QVariantMap desktopWallpapers READ desktopWallpapers NOTIFY changed)
    Q_PROPERTY(bool barMenus READ barMenus WRITE setBarMenus NOTIFY changed)
    Q_PROPERTY(bool barDate READ barDate WRITE setBarDate NOTIFY changed)
    Q_PROPERTY(bool barDesktops READ barDesktops WRITE setBarDesktops NOTIFY changed)
    Q_PROPERTY(QString iconSize READ iconSize WRITE setIconSize NOTIFY changed)
    Q_PROPERTY(bool iconsAligned READ iconsAligned WRITE setIconsAligned NOTIFY changed)
    Q_PROPERTY(bool clock READ clock WRITE setClock NOTIFY changed)
    Q_PROPERTY(bool agenda READ agenda WRITE setAgenda NOTIFY changed)
    Q_PROPERTY(bool performance READ performance WRITE setPerformance NOTIFY changed)
    Q_PROPERTY(bool media READ media WRITE setMedia NOTIFY changed)
    // 0 for Sunday and 1 for Monday.
    Q_PROPERTY(int weekStart READ weekStart WRITE setWeekStart NOTIFY changed)
    Q_PROPERTY(bool seconds READ seconds WRITE setSeconds NOTIFY changed)
    Q_PROPERTY(bool hours24 READ hours24 WRITE setHours24 NOTIFY changed)
    Q_PROPERTY(bool windowsSnap READ windowsSnap WRITE setWindowsSnap NOTIFY changed)
    Q_PROPERTY(bool windowsSuggest READ windowsSuggest WRITE setWindowsSuggest NOTIFY changed)
    Q_PROPERTY(bool windowsMaximize READ windowsMaximize WRITE setWindowsMaximize NOTIFY changed)
    Q_PROPERTY(bool welcomed READ welcomed WRITE setWelcomed NOTIFY changed)
    Q_PROPERTY(QString terminal READ terminal WRITE setTerminal NOTIFY changed)

public:
    explicit DesktopSettings(const KSharedConfig::Ptr &config, QObject *parent = nullptr);
    static DesktopSettings *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] const Desktop &desktop() const
    {
        return m_desktop.values();
    }

    [[nodiscard]] Arrangement arrangement() const
    {
        return desktop().arrangement;
    }
    [[nodiscard]] QString style() const;
    [[nodiscard]] QList<OwnStyle> ownStyles() const
    {
        return desktop().ownStyles;
    }
    [[nodiscard]] QString ownStyle() const;
    [[nodiscard]] QStringList pins() const
    {
        return desktop().pins;
    }
    [[nodiscard]] QStringList favorites() const
    {
        return desktop().favorites;
    }
    [[nodiscard]] QString wallpaper() const
    {
        return desktop().wallpaper;
    }
    [[nodiscard]] QString wallpaperFit() const
    {
        return desktop().wallpaperFit;
    }
    [[nodiscard]] int wallpaperBlur() const
    {
        return desktop().wallpaperBlur;
    }
    [[nodiscard]] int wallpaperDim() const
    {
        return desktop().wallpaperDim;
    }
    [[nodiscard]] int wallpaperMinutes() const
    {
        return desktop().wallpaperMinutes;
    }
    [[nodiscard]] bool wallpaperPerDesktop() const
    {
        return desktop().wallpaperPerDesktop;
    }
    [[nodiscard]] QVariantMap desktopWallpapers() const;
    [[nodiscard]] bool barMenus() const
    {
        return desktop().barMenus;
    }
    [[nodiscard]] bool barDate() const
    {
        return desktop().barDate;
    }
    [[nodiscard]] bool barDesktops() const
    {
        return desktop().barDesktops;
    }
    [[nodiscard]] QString iconSize() const
    {
        return desktop().iconSize;
    }
    [[nodiscard]] bool iconsAligned() const
    {
        return desktop().iconsAligned;
    }
    [[nodiscard]] bool clock() const
    {
        return desktop().clock;
    }
    [[nodiscard]] bool agenda() const
    {
        return desktop().agenda;
    }
    [[nodiscard]] bool performance() const
    {
        return desktop().performance;
    }
    [[nodiscard]] bool media() const
    {
        return desktop().media;
    }
    [[nodiscard]] int weekStart() const
    {
        return desktop().weekStart;
    }
    [[nodiscard]] bool seconds() const
    {
        return desktop().seconds;
    }
    [[nodiscard]] bool hours24() const
    {
        return desktop().hours24;
    }
    [[nodiscard]] bool windowsSnap() const
    {
        return desktop().windowsSnap;
    }
    [[nodiscard]] bool windowsSuggest() const
    {
        return desktop().windowsSuggest;
    }
    [[nodiscard]] bool windowsMaximize() const
    {
        return desktop().windowsMaximize;
    }
    [[nodiscard]] bool welcomed() const
    {
        return desktop().welcomed;
    }
    [[nodiscard]] QString terminal() const
    {
        return desktop().terminal;
    }

    void setArrangement(const Arrangement &value)
    {
        change(&Desktop::arrangement, value);
    }
    void setPins(const QStringList &value)
    {
        change(&Desktop::pins, value);
    }
    void setWallpaper(const QString &value)
    {
        change(&Desktop::wallpaper, value);
    }
    void setWallpaperFit(const QString &value)
    {
        change(&Desktop::wallpaperFit, value);
    }
    void setWallpaperBlur(int value)
    {
        change(&Desktop::wallpaperBlur, value);
    }
    void setWallpaperDim(int value)
    {
        change(&Desktop::wallpaperDim, value);
    }
    void setWallpaperMinutes(int value)
    {
        change(&Desktop::wallpaperMinutes, value);
    }
    void setWallpaperPerDesktop(bool value)
    {
        change(&Desktop::wallpaperPerDesktop, value);
    }
    void setBarMenus(bool value)
    {
        change(&Desktop::barMenus, value);
    }
    void setBarDate(bool value)
    {
        change(&Desktop::barDate, value);
    }
    void setBarDesktops(bool value)
    {
        change(&Desktop::barDesktops, value);
    }
    void setIconSize(const QString &value)
    {
        change(&Desktop::iconSize, value);
    }
    void setIconsAligned(bool value)
    {
        change(&Desktop::iconsAligned, value);
    }
    void setClock(bool value)
    {
        change(&Desktop::clock, value);
    }
    void setAgenda(bool value)
    {
        change(&Desktop::agenda, value);
    }
    void setPerformance(bool value)
    {
        change(&Desktop::performance, value);
    }
    void setMedia(bool value)
    {
        change(&Desktop::media, value);
    }
    void setWeekStart(int value)
    {
        change(&Desktop::weekStart, value);
    }
    void setSeconds(bool value)
    {
        change(&Desktop::seconds, value);
    }
    void setHours24(bool value)
    {
        change(&Desktop::hours24, value);
    }
    void setWindowsSnap(bool value)
    {
        change(&Desktop::windowsSnap, value);
    }
    void setWindowsSuggest(bool value)
    {
        change(&Desktop::windowsSuggest, value);
    }
    void setWindowsMaximize(bool value)
    {
        change(&Desktop::windowsMaximize, value);
    }
    void setWelcomed(bool value)
    {
        change(&Desktop::welcomed, value);
    }
    void setTerminal(const QString &value)
    {
        change(&Desktop::terminal, value);
    }

    // A style also changes the corners of the windows, which belong to the appearance.
    void useStyle(const QString &id);
    void useOwnStyle(const QString &name);
    // Stores the arrangement of now, in the place of one with the same name. False when the name cannot be used, or
    // when it was not stored.
    Q_INVOKABLE bool saveStyle(const QString &name);
    Q_INVOKABLE void removeStyle(const QString &name);
    // Without a name, the desktop goes back to the one of all.
    Q_INVOKABLE void setDesktopWallpaper(const QString &desktopId, const QString &wallpaper);
    // The picture of the person with this name, or empty when it is not there.
    Q_INVOKABLE [[nodiscard]] static QUrl ownWallpaper(const QString &id);
    Q_INVOKABLE void setPinned(const QString &application, bool pinned);
    Q_INVOKABLE void setFavorite(const QString &application, bool favorite);

Q_SIGNALS:
    void changed();
    // The change was refused or could not be written. The properties keep what is stored.
    void saveFailed();

private:
    // Stores the preferences with one of them changed.
    template <typename Value>
    void change(Value Desktop::*preference, const Value &value)
    {
        Desktop next = desktop();
        next.*preference = value;
        finish(m_desktop.save(next));
    }
    void use(const Arrangement &arrangement, int windowRadius);
    void finish(bool saved);

    StoredValues<Desktop> m_desktop;
    StoredValues<Appearance> m_appearance;
    KConfigWatcher::Ptr m_watcher;
};
} // namespace Orla
