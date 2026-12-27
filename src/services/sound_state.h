#pragma once

#include "process.h"

#include <QList>
#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

#include <cstdint>

namespace Orla
{
// An output or an input of sound, as the server has it.
struct SoundDevice {
    Q_GADGET
    QML_VALUE_TYPE(soundDevice)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString kind MEMBER kind)
    Q_PROPERTY(int volume MEMBER volume)
    Q_PROPERTY(bool muted MEMBER muted)
    Q_PROPERTY(int balance MEMBER balance)
    Q_PROPERTY(bool hasBalance MEMBER hasBalance)
    Q_PROPERTY(bool inUse MEMBER inUse)

public:
    QString id{}; // Its name in the server, which stays the same from one session to the next.
    std::uint32_t index = 0;
    QString name{};
    // Where it is: "computer", "headphones", "screen", "usb", "bluetooth" or "network".
    QString kind{};
    int volume = 0; // Percent. Another program may have set more than 100.
    bool muted = false;
    int balance = 0; // -100 (left) to 100 (right).
    bool hasBalance = false;
    bool inUse = false;

    bool operator==(const SoundDevice &) const = default;
};

// A program that has sound open, with all of its streams together.
struct SoundProgram {
    Q_GADGET
    QML_VALUE_TYPE(soundProgram)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString icon MEMBER icon)
    Q_PROPERTY(bool ownIcon MEMBER ownIcon)
    Q_PROPERTY(int volume MEMBER volume)
    Q_PROPERTY(bool muted MEMBER muted)

public:
    QString id{};
    QString name{};
    QString icon{};       // Its name in the theme of icons. It may not exist.
    bool ownIcon = false; // Or it is one of Orla.
    Process process{};
    int volume = 0;
    bool muted = false;

    bool operator==(const SoundProgram &) const = default;
};

struct SoundState {
    bool available = false;
    QList<SoundDevice> outputs{};
    QList<SoundDevice> inputs{};
    QList<SoundProgram> programs{};

    bool operator==(const SoundState &) const = default;
};
} // namespace Orla
