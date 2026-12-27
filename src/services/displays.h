#pragma once

#include "brightness.h"
#include "display_layout.h"

#include <QStringList>
#include <QVariant>

namespace Orla
{
// A monitor and what can change in it, as the settings show it.
struct DisplayInfo {
    Q_GADGET
    QML_VALUE_TYPE(displayInfo)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(bool on MEMBER on)
    Q_PROPERTY(bool turnsOff MEMBER turnsOff)
    Q_PROPERTY(bool primary MEMBER primary)
    Q_PROPERTY(QString size MEMBER size)
    Q_PROPERTY(QStringList sizes MEMBER sizes)
    Q_PROPERTY(double rate MEMBER rate)
    Q_PROPERTY(QList<double> rates MEMBER rates)
    Q_PROPERTY(int scale MEMBER scale)
    Q_PROPERTY(QList<int> scales MEMBER scales)
    Q_PROPERTY(int rotation MEMBER rotation)
    Q_PROPERTY(QString place MEMBER place)

public:
    QString id{}; // The name of its connector, as Qt also calls it.
    QString name{};
    bool on = true;
    // Whether the computer can turn it off at all.
    bool turnsOff = true;
    bool primary = false;
    // As "2560x1440", the largest first.
    QString size{};
    QStringList sizes{};
    // In hertz, of the size in use, the fastest first.
    double rate = 0;
    QList<double> rates{};
    // In percent. KWin may have chosen one that is not among those that Orla offers, and then it is there too.
    int scale = 100;
    QList<int> scales{};
    // How far it is turned, clockwise: 0, 90, 180 or 270.
    int rotation = 0;
    // "right:DP-2", "left:", "above:", "below:" or "same:", or empty when it is alone.
    QString place{};

    bool operator==(const DisplayInfo &) const = default;
};

// One change of a monitor: "on", "primary", "size", "rate", "scale", "rotation" or "place", with a value like the one
// of DisplayInfo.
struct DisplayChange {
    QString id{};
    QString what{};
    QVariant value{};

    // With these, the picture may not be there afterwards, so the person has to say that it is.
    [[nodiscard]] bool isRisky() const
    {
        return what != QLatin1StringView("primary") && (what != QLatin1StringView("place") || isSame());
    }

private:
    [[nodiscard]] bool isSame() const
    {
        return value.toString().startsWith(QLatin1StringView("same:"));
    }
};

[[nodiscard]] QList<DisplayInfo> displaysOf(const KScreen::ConfigPtr &config);
// The configuration with this change, and with the other monitors where they fit. Nothing when it asks for something
// that the monitor does not have, or would turn off the last one.
[[nodiscard]] KScreen::ConfigPtr withChange(const KScreen::ConfigPtr &config, const DisplayChange &change);

// The monitors of now with the values of before. One that went away and came back is another one for the compositor, so
// it is known by its connector. One that is not there cannot be changed.
[[nodiscard]] KScreen::ConfigPtr withValuesOf(const KScreen::ConfigPtr &before, const KScreen::ConfigPtr &now);

// The monitors of the computer, as the compositor has them now.
class Displays : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Also those that are turned off, in the order of their connectors.
    Q_PROPERTY(QList<Orla::DisplayInfo> list READ list NOTIFY changed)

public:
    explicit Displays(QObject *parent = nullptr, const ScreenAccess &access = ScreenAccess::ofCompositor());

    [[nodiscard]] const QList<DisplayInfo> &list() const
    {
        return m_list;
    }
    // Null until the compositor answers.
    [[nodiscard]] const KScreen::ConfigPtr &config() const
    {
        return m_config;
    }

    // Asks the shell for a change, which also asks the person whether it stays.
    Q_INVOKABLE void change(const QString &id, const QString &what, const QVariant &value);

Q_SIGNALS:
    void changed();
    // The shell or the compositor did not accept it.
    void refused();

private:
    void show();

    KScreen::ConfigPtr m_config;
    QList<DisplayInfo> m_list;
};
} // namespace Orla
