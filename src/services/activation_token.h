#pragma once

#include <QString>

#include <functional>

class QObject;
class QWindow;

namespace Orla
{
// Calls "work" with what lets the next window of an application take the focus, which this window has now. The token is
// empty when the compositor gives none: the person did not just use this window, or there is no window.
void whenActivationToken(QWindow *from, const QString &application, QObject *context,
                         const std::function<void(const QString &)> &work);
} // namespace Orla
