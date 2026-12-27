#include "wifi_network.h"

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// NM80211ApFlags and NM80211ApSecurityFlags.
constexpr std::uint32_t privacy = 0x1U;
constexpr std::uint32_t password = 0x100U;
constexpr std::uint32_t company = 0x200U | 0x2000U;
constexpr std::uint32_t simultaneous = 0x400U; // SAE, the one of WPA3.
constexpr std::uint32_t enhanced = 0x800U;     // OWE.
constexpr std::uint32_t enhancedOpen = enhanced | 0x1000U;
} // namespace

void describeSecurity(const WifiSecurity &numbers, WifiNetwork &network)
{
    const std::uint32_t all = numbers.wpa | numbers.rsn;
    if ((all & password) != 0 || (all & simultaneous) != 0) {
        network.access = u"password"_s;
        network.security = (all & password) == 0       ? u"WPA3"_s
                           : (all & simultaneous) != 0 ? u"WPA2/WPA3"_s
                           : numbers.rsn != 0          ? u"WPA2"_s
                                                       : u"WPA"_s;
    } else if ((all & company) != 0) {
        network.access = u"other"_s;
        network.security = u"802.1X"_s;
    } else if ((all & enhancedOpen) == 0 && (all != 0 || (numbers.flags & privacy) != 0)) {
        network.access = u"other"_s;
        network.security = u"WEP"_s;
    } else {
        network.access = u"open"_s;
        network.security.clear();
    }
}

QString keyManagement(const WifiSecurity &numbers)
{
    const std::uint32_t all = numbers.wpa | numbers.rsn;
    // Also enters with WPA3 where the network has both.
    return (all & password) != 0       ? u"wpa-psk"_s
           : (all & simultaneous) != 0 ? u"sae"_s
           : (all & enhanced) != 0     ? u"owe"_s
                                       : QString();
}

void describeFrequency(std::uint32_t megahertz, WifiNetwork &network)
{
    if (megahertz >= 5950) {
        network.band = u"6"_s;
        network.channel = static_cast<int>(megahertz - 5950) / 5;
    } else if (megahertz >= 5000) {
        network.band = u"5"_s;
        network.channel = static_cast<int>(megahertz - 5000) / 5;
    } else if (megahertz >= 2412) {
        network.band = u"2.4"_s;
        network.channel = megahertz == 2484 ? 14 : static_cast<int>(megahertz - 2407) / 5;
    }
}

// The steps that nmcli draws, with something for any network that is heard.
int signalLevel(int percent)
{
    return percent > 80 ? 4 : percent > 55 ? 3 : percent > 30 ? 2 : 1;
}

QString networkName(const QByteArray &ssid)
{
    return (ssid.isValidUtf8() ? QString::fromUtf8(ssid) : QString::fromLatin1(ssid)).simplified();
}
} // namespace Orla
