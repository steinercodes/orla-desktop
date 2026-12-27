#pragma once

#include "app_entry.h"
#include "item_model.h"
#include "load_reader.h"
#include "overview_screen.h"
#include "screen_layout.h"
#include "styles.h"

#include <QObject>

using namespace Qt::StringLiterals;

// Invented applications and virtual desktops for the parts of the shell.
class ShellSamples : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QObject *dock READ dock CONSTANT)
    Q_PROPERTY(QObject *desktops READ desktops CONSTANT)
    Q_PROPERTY(QList<Orla::AppEntry> favorites READ favorites CONSTANT)
    // Of the overview.
    Q_PROPERTY(QObject *cells READ cells CONSTANT)
    Q_PROPERTY(QObject *places READ places CONSTANT)

public:
    explicit ShellSamples(QObject *parent) : QObject(parent)
    {
        Orla::AppEntry firefox{.id = u"firefox.desktop"_s,
                               .application = u"firefox.desktop"_s,
                               .pin = u"browser"_s,
                               .name = u"Firefox"_s,
                               .icon = u"browser"_s,
                               .ownIcon = true,
                               .pinned = true};
        Orla::AppEntry terminal{.id = u"Alacritty.desktop"_s,
                                .application = u"Alacritty.desktop"_s,
                                .pin = u"terminal"_s,
                                .name = u"Alacritty"_s,
                                .icon = u"terminal"_s,
                                .ownIcon = true,
                                .pinned = true,
                                .active = true,
                                .windows = {u"1"_s}};
        m_dock.setItems({firefox, terminal});
        m_desktops.setItems({{.id = u"1"_s, .name = u"One"_s}, {.id = u"2"_s, .name = u"Two"_s}});
        for (int i = 1; i <= 40; ++i) {
            const QString name = u"Application %1"_s.arg(i);
            m_applications.append({.id = name, .application = name, .pin = name, .name = name});
        }
    }

    [[nodiscard]] QObject *dock()
    {
        return &m_dock;
    }
    [[nodiscard]] QObject *desktops()
    {
        return &m_desktops;
    }
    [[nodiscard]] QList<Orla::AppEntry> favorites() const
    {
        return m_dock.items();
    }
    [[nodiscard]] QObject *cells()
    {
        return &m_cells;
    }
    [[nodiscard]] QObject *places()
    {
        return &m_places;
    }
    // Windows with these names in a row, on the first of these desktops.
    Q_INVOKABLE void fillOverview(const QStringList &windows, const QStringList &desktops)
    {
        QList<Orla::WindowCell> cells;
        QList<Orla::WindowMark> marks;
        const Orla::AppEntry application = m_dock.items().at(1);
        for (int i = 0; i < windows.size(); ++i) {
            cells.append({.id = windows[i],
                          .title = windows[i],
                          .application = application,
                          .area = QRectF(40 + 340 * i, 320, 300, 200),
                          .scale = .5,
                          .canClose = windows[i] != "Fixed"_L1});
            marks.append({.application = application, .area = QRectF(20 + 5 * i, 20, 90, 60), .iconSize = 24});
        }
        QList<Orla::DesktopCell> places;
        for (const QString &name : desktops) {
            places.append({.id = name,
                           .name = name,
                           .current = places.isEmpty(),
                           .windows = places.isEmpty() ? marks : QList<Orla::WindowMark>()});
        }
        m_cells.setItems(cells);
        m_places.setItems(places);
    }
    Q_INVOKABLE [[nodiscard]] QList<Orla::AppEntry> search(const QString &text) const
    {
        QList<Orla::AppEntry> found = m_applications;
        found.removeIf(
            [&text](const Orla::AppEntry &entry) { return !entry.name.contains(text, Qt::CaseInsensitive); });
        return found;
    }
    Q_INVOKABLE [[nodiscard]] static Orla::ScreenLayout layout(const QString &style)
    {
        return Orla::screenLayout(Orla::findStyle(style)->arrangement, {1440, 900}, 2);
    }
    Q_INVOKABLE [[nodiscard]] static Orla::ScreenLayout layoutAt(const QString &style, int width, int height)
    {
        return Orla::screenLayout(Orla::findStyle(style)->arrangement, {width, height}, 2);
    }
    Q_INVOKABLE [[nodiscard]] static Orla::PartTemperature temperature(const QString &part, int degrees)
    {
        return {.part = part, .degrees = degrees};
    }
    // Without the bar, so that the dock also has the time.
    Q_INVOKABLE [[nodiscard]] static Orla::ScreenLayout verticalDock(const QString &dockStyle, int size)
    {
        return Orla::screenLayout({.barPosition = QStringLiteral("off"),
                                   .dockPosition = QStringLiteral("left"),
                                   .dockStyle = dockStyle,
                                   .dockSize = size},
                                  {1440, 900}, 2);
    }

private:
    Orla::ItemModel<Orla::AppEntry> m_dock;
    Orla::ItemModel<Orla::DesktopInfo> m_desktops;
    Orla::ItemModel<Orla::WindowCell> m_cells;
    Orla::ItemModel<Orla::DesktopCell> m_places;
    QList<Orla::AppEntry> m_applications;
};
