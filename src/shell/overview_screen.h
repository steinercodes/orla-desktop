#pragma once

#include "item_model.h"
#include "overview_layout.h"
#include "shell.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// A window in the overview.
struct WindowCell {
    Q_GADGET
    QML_VALUE_TYPE(windowCell)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(Orla::AppEntry application MEMBER application)
    Q_PROPERTY(QRectF area MEMBER area)
    Q_PROPERTY(double scale MEMBER scale)
    Q_PROPERTY(bool canClose MEMBER canClose)

public:
    QString id{};
    QString title{};
    AppEntry application{};
    QRectF area{}; // On its monitor.
    double scale = 1;
    bool canClose = true;

    bool operator==(const WindowCell &) const = default;
};

// Where a window is in the small picture of a virtual desktop.
struct WindowMark {
    Q_GADGET
    QML_VALUE_TYPE(windowMark)
    Q_PROPERTY(Orla::AppEntry application MEMBER application)
    Q_PROPERTY(QRectF area MEMBER area)
    Q_PROPERTY(int iconSize MEMBER iconSize)

public:
    AppEntry application{};
    QRectF area{};
    int iconSize = 0;

    bool operator==(const WindowMark &) const = default;
};

struct DesktopCell {
    Q_GADGET
    QML_VALUE_TYPE(desktopCell)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(bool current MEMBER current)
    Q_PROPERTY(QList<Orla::WindowMark> windows MEMBER windows)

public:
    QString id{};
    QString name{};
    bool current = false;
    QList<WindowMark> windows{}; // The highest one last.

    bool operator==(const DesktopCell &) const = default;
};

// What the overview has on one monitor. It only follows the windows while it is active.
class OverviewScreen : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(Orla::Shell *shell MEMBER m_shell WRITE setShell NOTIFY shellChanged REQUIRED)
    Q_PROPERTY(QString output MEMBER m_output NOTIFY wanted REQUIRED)
    // In the coordinates of all monitors together.
    Q_PROPERTY(QRect geometry MEMBER m_geometry NOTIFY wanted REQUIRED)
    Q_PROPERTY(Orla::ScreenLayout metrics MEMBER m_metrics NOTIFY wanted REQUIRED)
    Q_PROPERTY(bool active MEMBER m_active NOTIFY wanted)
    Q_PROPERTY(QAbstractItemModel *windows READ windows CONSTANT)
    Q_PROPERTY(QAbstractItemModel *desktops READ desktops CONSTANT)
    Q_PROPERTY(int windowCount READ windowCount NOTIFY changed)
    Q_PROPERTY(QRect room READ room NOTIFY changed)
    Q_PROPERTY(QSize miniature READ miniature NOTIFY changed)
    Q_PROPERTY(int windowsTop READ windowsTop NOTIFY changed)

public:
    explicit OverviewScreen(QObject *parent = nullptr);

    void setShell(Shell *shell);
    [[nodiscard]] ItemModel<WindowCell> *windows()
    {
        return &m_windows;
    }
    [[nodiscard]] ItemModel<DesktopCell> *desktops()
    {
        return &m_desktops;
    }
    [[nodiscard]] int windowCount() const
    {
        return m_windows.rowCount();
    }
    [[nodiscard]] QRect room() const
    {
        return m_measures.room;
    }
    [[nodiscard]] QSize miniature() const
    {
        return m_measures.miniature;
    }
    [[nodiscard]] int windowsTop() const
    {
        return m_measures.top;
    }
    // The windows and their places, with their middle in the coordinates of all monitors together, for the effect of
    // the compositor.
    Q_INVOKABLE [[nodiscard]] QVariantMap places() const;
    Q_INVOKABLE [[nodiscard]] QStringList windowIds() const;

Q_SIGNALS:
    void shellChanged();
    void wanted();
    void changed();

private:
    void update();
    [[nodiscard]] QList<WindowCell> currentWindows() const;
    [[nodiscard]] QList<DesktopCell> allDesktops() const;

    Shell *m_shell = nullptr;
    QString m_output;
    QRect m_geometry;
    ScreenLayout m_metrics;
    bool m_active = false;
    OverviewMeasures m_measures;
    ItemModel<WindowCell> m_windows;
    ItemModel<DesktopCell> m_desktops;
};
} // namespace Orla
