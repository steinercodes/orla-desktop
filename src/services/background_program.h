#pragma once

#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// A program that goes on without a window, and what it offers meanwhile. All of its texts are plain.
struct BackgroundProgram {
    Q_GADGET
    QML_VALUE_TYPE(backgroundProgram)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString application MEMBER application)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString note MEMBER note)
    Q_PROPERTY(QString picture MEMBER picture)
    Q_PROPERTY(bool bright MEMBER bright)
    Q_PROPERTY(bool urgent MEMBER urgent)
    Q_PROPERTY(bool hasMenu MEMBER hasMenu)
    Q_PROPERTY(bool onlyMenu MEMBER onlyMenu)

public:
    QString id{};
    QString application{}; // Its desktop entry, or empty for a program that is not an installed application.
    QString name{};
    QString note{};
    QString picture{};    // Of BackgroundPrograms::picture(), or empty. It changes when the picture does.
    bool bright = false;  // The picture is made for something dark behind it.
    bool urgent = false;  // It wants the person.
    bool hasMenu = false; // One that Orla can show.
    bool onlyMenu = false;

    bool operator==(const BackgroundProgram &) const = default;
};
} // namespace Orla
