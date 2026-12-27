#pragma once

#include <functional>

class QObject;

namespace Orla
{
// Runs "close" once, when the system asks this program to end. "owner" lives as long as the program. To be called
// before anything opens another thread, such as D-Bus, because the signal would reach that one.
void closeOnSignals(QObject &owner, const std::function<void()> &close);
// For a program that this one starts, in its own process: a blocked signal would stay blocked there.
void releaseSignals();
} // namespace Orla
