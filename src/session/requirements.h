#pragma once

#include "session_environment.h"

namespace Orla
{
// What has to be there before a session of Orla can begin. Without the program that locks the screen, KWin would open a
// locked session instead of keeping it closed (ADR 0004), so its absence is a reason not to begin at all. The login
// screen has nothing to lock.
//
// "prefix" is where Orla is installed, such as /usr, and "system" is where KWin is.
QStringList missingParts(const QString &prefix, const QString &system, Purpose purpose = Purpose::Desktop);
} // namespace Orla
