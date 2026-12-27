#pragma once

#include "choice.h"

#include <QImage>
#include <QObject>

#include <functional>
#include <optional>

namespace Orla
{
// Takes pictures through org.kde.KWin.ScreenShot2.
class ScreenGrabber : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    // The image is null when the compositor refuses or stops answering.
    using Callback = std::function<void(const QImage &image)>;

    // Without a choice, all of the monitors. What was hidden before this call is not in the picture.
    void grab(const std::optional<Choice> &choice, Callback callback);
};
} // namespace Orla
