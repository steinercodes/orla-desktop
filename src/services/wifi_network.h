#pragma once

#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

#include <cstdint>

namespace Orla
{
// A wireless network that is near or saved, with all of its access points together.
struct WifiNetwork {
    Q_GADGET
    QML_VALUE_TYPE(wifiNetwork)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(int level MEMBER level)
    Q_PROPERTY(QString band MEMBER band)
    Q_PROPERTY(int channel MEMBER channel)
    Q_PROPERTY(QString security MEMBER security)
    Q_PROPERTY(QString access MEMBER access)
    Q_PROPERTY(QString step MEMBER step)
    Q_PROPERTY(bool current MEMBER current)
    Q_PROPERTY(bool saved MEMBER saved)
    Q_PROPERTY(bool hidden MEMBER hidden)
    Q_PROPERTY(bool automatic MEMBER automatic)
    Q_PROPERTY(bool limited MEMBER limited)
    Q_PROPERTY(bool privateAddress MEMBER privateAddress)
    Q_PROPERTY(bool addressWaits MEMBER addressWaits)
    Q_PROPERTY(QString nameServer MEMBER nameServer)
    Q_PROPERTY(int rate MEMBER rate)
    Q_PROPERTY(QString address MEMBER address)
    Q_PROPERTY(QString gateway MEMBER gateway)
    Q_PROPERTY(QString hardwareAddress MEMBER hardwareAddress)

public:
    QString id{}; // The bytes of its name, because they do not have to be text.
    QString name{};
    int level = 0;  // 1 to 4, or 0 when it is not near.
    QString band{}; // "2.4", "5" or "6" GHz.
    int channel = 0;
    QString security{}; // "WPA2", or empty when anyone can enter.
    // What it needs: "open", "password", or "other", which is a network of a company or one with WEP.
    QString access{};
    // While it is being joined: "connecting", "checking" or "address".
    QString step{};
    bool current = false;

    bool saved = false;
    bool hidden = false;
    // What is saved for it.
    bool automatic = true;
    bool limited = false;
    bool privateAddress = false;
    QString nameServer{}; // "", "fast", "family", or "other" for one that another program chose.

    // Only of the current one.
    int rate = 0; // Mb/s.
    QString address{};
    QString gateway{};
    QString hardwareAddress{};
    bool addressWaits = false; // For the next connection, to be private or not.

    bool operator==(const WifiNetwork &) const = default;
};

// The numbers of an access point, as NetworkManager has them.
struct WifiSecurity {
    std::uint32_t flags = 0;
    std::uint32_t wpa = 0;
    std::uint32_t rsn = 0;
};
void describeSecurity(const WifiSecurity &numbers, WifiNetwork &network);
// The value for "key-mgmt", or empty for a network without any.
[[nodiscard]] QString keyManagement(const WifiSecurity &numbers);
void describeFrequency(std::uint32_t megahertz, WifiNetwork &network);
[[nodiscard]] int signalLevel(int percent);
[[nodiscard]] QString networkName(const QByteArray &ssid);
} // namespace Orla
