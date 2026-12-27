#pragma once

#include "application.h"
#include "launch_command.h"

#include <QFileSystemWatcher>
#include <QObject>
#include <QString>
#include <QTimer>

#include <optional>

namespace Orla
{
// The applications that are installed, and how to open them. The browser and the terminal are external applications
// with the name and icon that the design gives to their places (dados/native-profile.json).
class AppCatalog : public QObject
{
    Q_OBJECT

public:
    explicit AppCatalog(QObject *parent = nullptr);

    // Sorted by name.
    [[nodiscard]] const Applications &applications() const
    {
        return m_applications;
    }
    [[nodiscard]] const Application *find(const QString &id) const;
    // The ids behind "browser" and "terminal", or empty.
    [[nodiscard]] QString browser() const
    {
        return m_browser;
    }
    [[nodiscard]] QString terminal() const
    {
        return m_terminal;
    }

    // The one that the person chose, or empty for the proposed one.
    void setTerminal(const QString &id);

    // Looks for programs that were installed or removed. Done on its own when their directories change.
    void refresh();

    // Starts the application on its own: it goes on when the program that opened it ends. The token lets its window
    // take the focus. The arguments go after its own, only for the applications of Orla.
    [[nodiscard]] std::optional<LaunchProblem> launch(const QString &id, const QString &activationToken = {},
                                                      const QStringList &arguments = {}) const;

Q_SIGNALS:
    void changed();

private:
    void read();
    void watchDirectories();

    QFileSystemWatcher m_directories;
    QTimer m_settled;
    QFileSystemWatcher m_choices;
    QTimer m_chosen;
    Applications m_applications;
    QString m_browser;
    QString m_terminal;
    QString m_chosenTerminal;
};
} // namespace Orla
