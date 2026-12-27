#pragma once

#include "application.h"

#include <QString>
#include <QStringList>

namespace Orla
{
// What opens links, as the specification of MIME applications has it: first the choice for this desktop, then the one
// for all of them. Empty when there is none, or when it is not installed.
[[nodiscard]] QString chosenBrowser();

// What shows a folder: the choice of the person in the same way, or the first installed one that is made for that. Many
// other programs say that they open folders, such as those that write code.
[[nodiscard]] QString folderViewer();

// Only for the sessions of Orla, in "orla-mimeapps.list", which other desktops do not read. False outside of one, or
// when it could not be written.
[[nodiscard]] bool chooseBrowser(const QString &id);

// The file with that choice, or empty outside of a session of Orla.
[[nodiscard]] QString ownChoicesFile();

// What takes the places of the browser and of the terminal (dados/native-profile.json): what the person chose, also
// when its entry is hidden from menus, then the proposed one, and then any other. Empty when there is none.
[[nodiscard]] QString proposedBrowser();
[[nodiscard]] QString proposedTerminal(const QString &chosen);

// What opens this type of file, the default one first. The types that are more general count too: what opens a text
// opens the code of a program.
[[nodiscard]] QStringList applicationsFor(const QString &type);
// As chooseBrowser().
[[nodiscard]] bool chooseApplication(const QString &type, const QString &id);

// The ids of the installed ones that can take each place, in any order.
[[nodiscard]] QStringList installedBrowsers();
[[nodiscard]] QStringList installedTerminals();
} // namespace Orla
