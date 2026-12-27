#include "power_mode.h"

#include "appearance_settings.h"
#include "pending_call.h"

#include <QDBusArgument>
#include <QQmlEngine>

#include <array>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto profilesInterface = "org.freedesktop.UPower.PowerProfiles"_L1;

struct Name {
    QLatin1StringView mode;
    QLatin1StringView profile;
};
constexpr std::array names{Name{.mode = "balanced"_L1, .profile = "balanced"_L1},
                           Name{.mode = "saver"_L1, .profile = "power-saver"_L1},
                           Name{.mode = "performance"_L1, .profile = "performance"_L1}};
} // namespace

PowerMode::PowerMode(const QDBusConnection &bus, AppearanceSettings *appearance, QObject *parent)
    : QObject(parent), m_service(bus, u"org.freedesktop.UPower.PowerProfiles"_s,
                                 u"/org/freedesktop/UPower/PowerProfiles"_s, {profilesInterface}),
      m_appearance(appearance)
{
    connect(&m_service, &BusObject::changed, this, &PowerMode::follow);
    connect(appearance, &AppearanceSettings::changed, this, &PowerMode::changed);
}

PowerMode *PowerMode::create(QQmlEngine *engine, QJSEngine *)
{
    return new PowerMode(QDBusConnection::systemBus(),
                         engine->singletonInstance<AppearanceSettings *>("Orla.Settings", "Appearance"), engine);
}

QString PowerMode::mode() const
{
    if (!isAvailable()) {
        return m_appearance->powerSaving() ? u"saver"_s : u"balanced"_s;
    }
    const QString active = m_service.value(profilesInterface, u"ActiveProfile"_s).toString();
    const auto known = std::ranges::find(names, active, &Name::profile);
    return known == names.end() ? u"balanced"_s : QString(known->mode);
}

QStringList PowerMode::modes() const
{
    if (!isAvailable()) {
        return {u"balanced"_s, u"saver"_s};
    }
    const auto offered = qdbus_cast<QList<QVariantMap>>(m_service.value(profilesInterface, u"Profiles"_s));
    QStringList result;
    for (const Name &name : names) {
        const auto isThis = [&name](const QVariantMap &profile) {
            return profile.value(u"Profile"_s).toString() == name.profile;
        };
        if (std::ranges::any_of(offered, isThis)) {
            result.append(name.mode);
        }
    }
    return result;
}

void PowerMode::setMode(const QString &mode)
{
    const auto known = std::ranges::find(names, mode, &Name::mode);
    if (known == names.end() || !modes().contains(mode) || mode == this->mode()) {
        return;
    }
    if (!isAvailable()) {
        m_appearance->setPowerSaving(mode == "saver"_L1);
        return;
    }
    whenAnswered(m_service.set(profilesInterface, u"ActiveProfile"_s, QString(known->profile)), this,
                 [this](const QDBusPendingCall &answer) {
                     if (answer.isError()) {
                         Q_EMIT refused();
                         // What was chosen on the screen goes back to what it is.
                         Q_EMIT changed();
                     }
                 });
}

// Every program of Orla reads the preference, and only two of them this service.
void PowerMode::follow()
{
    if (isAvailable()) {
        m_appearance->setPowerSaving(mode() == "saver"_L1);
    }
    Q_EMIT changed();
}
} // namespace Orla
