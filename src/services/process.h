#pragma once

#include <QString>
#include <QStringList>

#include <functional>

namespace Orla
{
// Another program of this computer, as far as anybody can tell from outside. All of it is what the program itself says,
// so it helps to recognize one and is never a reason to trust it.
struct Process {
    QString entry{};   // The desktop entry that the session started, or empty.
    QString program{}; // The name of its file, or the one of the script that it runs.

    bool operator==(const Process &) const = default;
};
[[nodiscard]] Process processOf(qint64 pid);
// The desktop entry in the name of a group of processes, such as /app.slice/app-gnome-discord-157558.scope.
[[nodiscard]] QString entryOfGroup(const QByteArray &group);

// As the menu of applications calls it, or else as its file is called.
[[nodiscard]] QString nameOf(const Process &process);

// The names of those that have something open in this folder. Only those of the same person.
[[nodiscard]] QStringList programsIn(const QString &folder);

// The installed application that a program is, for a module that does not know the applications.
struct KnownProgram {
    QString application{}; // Its desktop entry, or empty.
    QString name{};        // For the person, or empty when nothing is known.
    QString icon{};        // In the theme of icons, or one of Orla.
    bool ownIcon = false;
};
using Recognize = std::function<KnownProgram(const Process &)>;
} // namespace Orla
