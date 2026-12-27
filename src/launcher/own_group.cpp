#include "own_group.h"

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusVariant>
#include <QList>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr QLatin1StringView suffix(".desktop");
} // namespace

// The types of StartTransientUnit: a(sv) and a(sa(sv)).
struct UnitProperty {
    QString name;
    QDBusVariant value;
};
struct ExtraUnit {
    QString name;
    QList<UnitProperty> properties;
};

QDBusArgument &operator<<(QDBusArgument &argument, const UnitProperty &property)
{
    argument.beginStructure();
    argument << property.name << property.value;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, UnitProperty &property)
{
    argument.beginStructure();
    argument >> property.name >> property.value;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}
QDBusArgument &operator<<(QDBusArgument &argument, const ExtraUnit &unit)
{
    argument.beginStructure();
    argument << unit.name << unit.properties;
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, ExtraUnit &unit)
{
    argument.beginStructure();
    argument >> unit.name >> unit.properties;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}

QString ownGroupOf(const QString &application, qint64 pid)
{
    const QString entry = application.endsWith(suffix) ? application.chopped(suffix.size()) : application;
    QString name;
    for (const char letter : entry.toUtf8()) {
        const bool isPlain = (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') ||
                             (letter >= '0' && letter <= '9') || letter == ':' || letter == '_' || letter == '.';
        name += isPlain ? QString(QLatin1Char(letter))
                        : uR"(\x%1)"_s.arg(static_cast<uint>(static_cast<uchar>(letter)), 2, 16, QLatin1Char('0'));
    }
    return u"app-orla-%1-%2.scope"_s.arg(name).arg(pid);
}

void giveOwnGroup(const QString &application, qint64 pid)
{
    qDBusRegisterMetaType<UnitProperty>();
    qDBusRegisterMetaType<QList<UnitProperty>>();
    qDBusRegisterMetaType<ExtraUnit>();
    qDBusRegisterMetaType<QList<ExtraUnit>>();
    QDBusMessage call = QDBusMessage::createMethodCall(u"org.freedesktop.systemd1"_s, u"/org/freedesktop/systemd1"_s,
                                                       u"org.freedesktop.systemd1.Manager"_s, u"StartTransientUnit"_s);
    const QList<UnitProperty> properties{
        {u"PIDs"_s, QDBusVariant(QVariant::fromValue(QList<uint>{static_cast<uint>(pid)}))},
        {u"Slice"_s, QDBusVariant(u"app.slice"_s)},
        {u"Description"_s, QDBusVariant(application)},
        // Also one that failed goes away.
        {u"CollectMode"_s, QDBusVariant(u"inactive-or-failed"_s)},
    };
    call.setArguments({ownGroupOf(application, pid), u"fail"_s, QVariant::fromValue(properties),
                       QVariant::fromValue(QList<ExtraUnit>())});
    // The one of the session answers, or nobody does. The program is already open either way.
    call.setAutoStartService(false);
    QDBusConnection::sessionBus().send(call);
}
} // namespace Orla
