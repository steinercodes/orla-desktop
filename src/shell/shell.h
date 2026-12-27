#pragma once

#include "app_entry.h"
#include "item_model.h"
#include "output_model.h"
#include "screen_layout.h"
#include "window_places.h"

#include <QJSValue>
#include <QObject>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

#include <functional>
#include <memory>

namespace Orla
{
class DesktopSettings;

struct ForeignWindowInfo {
    Q_GADGET
    QML_FOREIGN(Orla::WindowInfo)
    QML_VALUE_TYPE(windowInfo)
};
struct ForeignDesktopInfo {
    Q_GADGET
    QML_FOREIGN(Orla::DesktopInfo)
    QML_VALUE_TYPE(desktopInfo)
};

// What the shell shows and does, for QML: applications, windows, virtual desktops and monitors.
class Shell : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QAbstractItemModel *outputs READ outputs CONSTANT)
    Q_PROPERTY(QAbstractItemModel *dock READ dock CONSTANT)
    Q_PROPERTY(QAbstractItemModel *desktops READ desktops CONSTANT)
    Q_PROPERTY(int desktopCount READ desktopCount NOTIFY changed)
    // The same with how many windows each has, for ShellCommands::state.
    Q_PROPERTY(QVariantList desktopStates READ desktopStates NOTIFY changed)
    Q_PROPERTY(QString currentDesktop READ currentDesktop NOTIFY changed)
    // How many applications the dock has to fit.
    Q_PROPERTY(int applicationCount READ applicationCount NOTIFY changed)
    // Those of this desktop, in the order they were opened.
    Q_PROPERTY(QList<Orla::WindowInfo> windows READ windows NOTIFY changed)
    // Its id is empty when no window is active. While the bar, the dock or a menu has the keyboard, the window that had
    // it.
    Q_PROPERTY(Orla::WindowInfo activeWindow READ activeWindow NOTIFY changed)
    Q_PROPERTY(Orla::AppEntry activeApplication READ activeApplication NOTIFY changed)
    // Of any desktop.
    Q_PROPERTY(bool hasWindows READ hasWindows NOTIFY changed)
    Q_PROPERTY(bool movingFiles READ isMovingFiles WRITE setMovingFiles NOTIFY movingFilesChanged)
    // It opened again after several failures: with the default preferences, without writing any.
    Q_PROPERTY(bool safe READ isSafe CONSTANT)

public:
    Shell(std::unique_ptr<AppCatalog> catalog, std::unique_ptr<Workspace> workspace, DesktopSettings &settings,
          QObject *parent = nullptr);
    ~Shell() override;
    static Shell *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] OutputModel *outputs()
    {
        return &m_outputs;
    }
    [[nodiscard]] QAbstractItemModel *dock()
    {
        return &m_dock;
    }
    [[nodiscard]] QAbstractItemModel *desktops()
    {
        return &m_desktops;
    }
    [[nodiscard]] int desktopCount() const
    {
        return m_desktops.rowCount();
    }
    [[nodiscard]] QVariantList desktopStates() const;
    [[nodiscard]] QString currentDesktop() const
    {
        return m_around.currentDesktop;
    }
    [[nodiscard]] int applicationCount() const
    {
        return m_applicationCount;
    }
    [[nodiscard]] QList<WindowInfo> windows() const;
    [[nodiscard]] bool hasWindows() const
    {
        return !m_around.windows.isEmpty();
    }
    // Those of a monitor, on this desktop or another one.
    [[nodiscard]] QList<WindowInfo> windowsOn(const QString &output, const QString &desktop) const;
    [[nodiscard]] const QList<DesktopInfo> &desktopList() const
    {
        return m_desktops.items();
    }
    [[nodiscard]] WindowInfo activeWindow() const;
    [[nodiscard]] AppEntry activeApplication() const;
    [[nodiscard]] static bool isSafe();

    Q_INVOKABLE [[nodiscard]] Orla::ScreenLayout layout(const Orla::Arrangement &arrangement, const QRect &screen,
                                                        int applications, bool hasDock) const;
    // Whether a window of this desktop is over this area, in the coordinates of all monitors together.
    Q_INVOKABLE [[nodiscard]] bool isCovered(const QRect &area) const;
    Q_INVOKABLE [[nodiscard]] Orla::WindowInfo window(const QString &id) const;
    Q_INVOKABLE [[nodiscard]] Orla::AppEntry applicationOf(const QString &window) const;
    // On which monitor a position in a window is, and where there. The monitor has no name when the window is not
    // known.
    Q_INVOKABLE [[nodiscard]] Orla::ScreenPart locate(const QString &window, const QPointF &position) const;
    // The monitor that shows most of it.
    Q_INVOKABLE [[nodiscard]] QString outputOf(const QString &window) const;
    // Where a window can go.
    Q_INVOKABLE [[nodiscard]] QList<Orla::DesktopInfo> otherDesktops(const Orla::WindowInfo &window) const;

    // The menu of applications.
    Q_INVOKABLE [[nodiscard]] QList<Orla::AppEntry> applications(const QString &search) const;
    Q_INVOKABLE [[nodiscard]] QList<Orla::AppEntry> favorites() const;
    // How an entry calls what the preferences have by this name.
    Q_INVOKABLE [[nodiscard]] QString nameOfPin(const QString &pin) const;
    // With an empty id when it is not installed.
    Q_INVOKABLE [[nodiscard]] Orla::AppEntry application(const QString &id) const;
    // The one that a program says to be: the name of a desktop entry, or its own name when it has none.
    [[nodiscard]] AppEntry applicationNamed(const QString &entry, const QString &name) const;
    Q_INVOKABLE void lookForNewApplications();

    // A click on the dock: opens it, brings a window of it to the front, or puts away the only one.
    Q_INVOKABLE void use(const Orla::AppEntry &entry, QQuickWindow *from);
    // Always opens it. "from" is the window where the person asked.
    Q_INVOKABLE void open(const Orla::AppEntry &entry, QQuickWindow *from);

    // Its window that was used last, or a new one.
    Q_INVOKABLE void turnTo(const QString &application, const QString &activationToken);
    // Calls the function with a token for a window of this application, or an empty one. "from" is where the person
    // asked.
    Q_INVOKABLE void withToken(QQuickWindow *from, const QString &application, const QJSValue &function);

    // A page of the web, in the browser of Orla.
    Q_INVOKABLE void openAddress(const QString &address, QQuickWindow *from, const QString &activationToken = {});
    // In the application that shows folders: in a window that is already open, or in "another" one. Also the trash,
    // "trash:/".
    Q_INVOKABLE void openFolder(const QUrl &folder, QQuickWindow *from, bool another = false);
    // For another program, in the same application: these files in their folders, or what is known about them.
    void showFiles(const QList<QUrl> &files, bool withProperties, const QString &activationToken);
    void showFolders(const QList<QUrl> &folders, const QString &activationToken);
    // One of the texts of resources/help. Empty when it is not there.
    Q_INVOKABLE [[nodiscard]] static QUrl helpFile(const QString &name);

    Q_INVOKABLE void activate(const QString &window);
    // Gives the keyboard back to the active window, after the bar or the dock had it.
    Q_INVOKABLE void returnKeyboard();
    Q_INVOKABLE void setMinimized(const QString &window, bool minimized);
    Q_INVOKABLE void setMaximized(const QString &window, bool maximized);
    Q_INVOKABLE void setKeptAbove(const QString &window, bool above);
    Q_INVOKABLE void close(const QStringList &windows);
    Q_INVOKABLE void moveTo(const QString &window, const QString &desktop);
    // The browser or the terminal that the person chose, or an application by its id.
    Q_INVOKABLE void openPlace(const QString &place, const QString &activationToken);
    // The settings of Orla, in this section of apps/settings/qml/Sections.qml or where they were.
    // "thing" is something with a page of its own there, such as a network. When the person asked in another program,
    // there is a token of that one instead of a window.
    Q_INVOKABLE void openSettings(const QString &section, QQuickWindow *from, const QString &thing = {},
                                  const QString &activationToken = {});
    // The clock of Orla, at its timer or where it was.
    Q_INVOKABLE void openClock(bool atTimer, QQuickWindow *from, const QString &activationToken = {});
    // At a day, as Agenda writes it, or at today when it is empty.
    Q_INVOKABLE void openCalendar(const QString &day, QQuickWindow *from, const QString &activationToken = {});
    // What the person chose to open together with the session.
    void openAtStart();
    // To a new desktop, which is also shown. Without a window, only that.
    Q_INVOKABLE void moveToNew(const QString &window);
    // The same without going there.
    Q_INVOKABLE void sendToNew(const QString &window);
    Q_INVOKABLE void activateDesktop(const QString &desktop);
    // The one that many places after or before this one, without going around.
    Q_INVOKABLE void stepDesktop(int step);
    Q_INVOKABLE void addDesktop();
    // Without going there.
    Q_INVOKABLE void addDesktopBehind();
    Q_INVOKABLE void renameDesktop(const QString &desktop, const QString &name);
    Q_INVOKABLE void removeDesktop(const QString &desktop);
    Q_INVOKABLE void showDesktop();

    // Closes the applications and ends the session.
    Q_INVOKABLE void leave();
    // Files are being copied or moved in this program. The end of the session would cut that in the middle.
    [[nodiscard]] bool isMovingFiles() const
    {
        return m_isMovingFiles;
    }
    void setMovingFiles(bool moving);
    // For what the windows have to close.
    enum class Purpose : quint8 { Leave, Restart, TurnOff };
    // Closes every application, waits for the files that are on their way, and then calls the first function. If one of
    // them stays, because it asks what to do with a document, the session goes on, the person knows why, and the second
    // function is called. Asking again for the same does it anyway.
    void closeAll(Purpose purpose, const std::function<void()> &then, const std::function<void()> &otherwise = {});
    // In the normal mode.
    Q_INVOKABLE void reopen();

Q_SIGNALS:
    void changed();
    void movingFilesChanged();
    // The list of applications is another one.
    void applicationsChanged();
    // A short text for the person.
    void message(const QString &text);
    // Also of an application that was already open.
    void windowOpened();
    // The person turned to a window or opened an application.
    void turnedToWindow();

private:
    void update();
    void updateActive();
    void someoneStayed();
    // Goes on when nothing is left that would be lost.
    void finishClosing();
    [[nodiscard]] bool isAllClosed() const;
    void start(const AppEntry &entry, const QString &activationToken, const QStringList &arguments = {});
    void openOwn(const QString &id, const QString &name, const QStringList &arguments, QQuickWindow *from,
                 const QString &activationToken);
    void startFrom(QQuickWindow *from, const QString &activationToken, const AppEntry &entry,
                   const QStringList &arguments = {});
    // The application that shows folders. Says when there is none.
    [[nodiscard]] std::optional<AppEntry> viewer();
    // The window that goes to a new desktop, if any, and whether the person goes too.
    struct Arrival {
        QString window{};
        bool shown = true;
    };
    void addDesktopFor(const Arrival &arrival);
    [[nodiscard]] QString newDesktopName() const;
    [[nodiscard]] static QString explain(const QString &name, LaunchProblem problem);

    std::unique_ptr<AppCatalog> m_catalog;
    std::unique_ptr<Workspace> m_workspace;
    DesktopSettings &m_settings;
    Surroundings m_around;
    QString m_active;
    // Where the keyboard goes back to. Kept when no window is active, which is also so for a moment on a busy computer
    // while the shell gets the keyboard.
    QString m_lastUsed;
    QTimer m_inactive;
    OutputModel m_outputs;
    ItemModel<AppEntry> m_dock;
    ItemModel<DesktopInfo> m_desktops;
    int m_applicationCount = 0;
    // While the windows close.
    struct Closing {
        Purpose purpose;
        std::function<void()> then;
        std::function<void()> otherwise;
    };
    std::optional<Closing> m_closing;
    QTimer m_patience;
    std::optional<Purpose> m_insisting; // Someone stayed, a moment ago.
    bool m_isMovingFiles = false;
    // Orla's own application of files is there, which without a window is only so until its work ends.
    bool m_isFilesOpen = false;
    std::optional<Arrival> m_arrival; // While a new desktop is awaited.
};
} // namespace Orla
