#pragma once

#include <QStringList>

namespace Orla
{
// The exit code of a program that the system could not load.
constexpr int cannotLoad = 127;

// The libraries that a program needs and that are not in the system, such as when one of them was updated to a version
// that is not compatible anymore, before Orla was built again. When all of them are there, the first symbols that they
// do not have anymore. The program itself does not run.
QStringList missingLibraries(const QString &program);
} // namespace Orla
