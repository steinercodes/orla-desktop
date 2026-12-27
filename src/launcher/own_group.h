#pragma once

#include <QString>

namespace Orla
{
// Asks systemd for a group of its own for a program that was just opened, as its rules for desktops want
// (https://systemd.io/DESKTOP_ENVIRONMENTS). By the name of the group, the portals and Orla know which application asks
// for something. Without systemd, as in a nested session, the program goes on where it is.
void giveOwnGroup(const QString &application, qint64 pid);

// Such as "app-orla-org.orla.Files-1234.scope". Whatever has a meaning for systemd is written as it does.
[[nodiscard]] QString ownGroupOf(const QString &application, qint64 pid);
} // namespace Orla
