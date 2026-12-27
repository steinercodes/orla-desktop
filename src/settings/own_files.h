#pragma once

#include <QString>

class QQmlEngine;

namespace Orla
{
// Where the files of Orla are. The build directory looks like an installation, so a program finds them in the same way
// in both, from its own place.

// The modules are where Qt has all of the others, once Orla is installed. A program of the build directory finds them
// beside its own directory.
void findOwnModules(QQmlEngine &engine);
// A program that only other programs of Orla start.
QString helperProgram(const QString &name);
} // namespace Orla
