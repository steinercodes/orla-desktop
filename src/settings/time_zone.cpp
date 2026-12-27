#include "time_zone.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QPointer>
#include <QQmlEngine>

#include <ctime>

using namespace Qt::StringLiterals;

namespace Orla
{
TimeZone &TimeZone::ofThisComputer()
{
    static QPointer<TimeZone> one;
    if (!one) {
        one = new TimeZone;
        // Not longer than the connection to the bus.
        one->setParent(QCoreApplication::instance());
    }
    return *one;
}

TimeZone *TimeZone::create(QQmlEngine *, QJSEngine *)
{
    TimeZone *one = &ofThisComputer();
    QQmlEngine::setObjectOwnership(one, QQmlEngine::CppOwnership);
    return one;
}

// Without a word to the service, which does not have to start for this.
TimeZone::TimeZone()
{
    QDBusConnection::systemBus().connect(QString(), u"/org/freedesktop/timedate1"_s,
                                         u"org.freedesktop.DBus.Properties"_s, u"PropertiesChanged"_s, this,
                                         SLOT(look(QDBusMessage)));
}

void TimeZone::look(const QDBusMessage &message)
{
    const QVariantList arguments = message.arguments();
    if (arguments.size() < 3 || arguments.at(0) != u"org.freedesktop.timedate1"_s) {
        return;
    }
    const auto changes = qdbus_cast<QVariantMap>(arguments.at(1));
    if (changes.contains(u"Timezone"_s) || arguments.at(2).toStringList().contains(u"Timezone"_s)) {
        tzset();
        Q_EMIT changed();
    }
}
} // namespace Orla
