#pragma once

#include <QImage>
#include <QQuickImageResponse>
#include <QString>
#include <QThreadPool>

#include <functional>

namespace Orla
{
// The answer of an image provider that reads the picture in one of these threads. One that nobody waits for anymore is
// not read. "complaint" is what Qt Quick says when there is no picture; without it, it says nothing.
[[nodiscard]] QQuickImageResponse *answerWith(QThreadPool &threads, const std::function<QImage()> &read,
                                              const QString &complaint = {});
} // namespace Orla
