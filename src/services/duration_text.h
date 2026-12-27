#pragma once

#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Both take milliseconds. What is left of a second is one more second: a timer shows 00:00 only at its end.
[[nodiscard]] QString secondsText(qint64 duration);    // "05:00", or "1:02:03".
[[nodiscard]] QString hundredthsText(qint64 duration); // "00:12,34".
// Where something that plays is: "0:07", or "1:02:03". Only whole seconds count.
[[nodiscard]] QString positionText(qint64 position);
// For who hears it: "5 minutes and 3 seconds".
[[nodiscard]] QString spokenDuration(qint64 duration);

class DurationText : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    using QObject::QObject;

    Q_INVOKABLE [[nodiscard]] static QString seconds(qint64 duration)
    {
        return secondsText(duration);
    }
    Q_INVOKABLE [[nodiscard]] static QString hundredths(qint64 duration)
    {
        return hundredthsText(duration);
    }
    Q_INVOKABLE [[nodiscard]] static QString position(qint64 position)
    {
        return positionText(position);
    }
    Q_INVOKABLE [[nodiscard]] static QString spoken(qint64 duration)
    {
        return spokenDuration(duration);
    }
};
} // namespace Orla
