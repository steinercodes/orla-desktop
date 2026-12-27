#include "kde_shortcut_registry.h"

#include <KGlobalAccel>
#include <KGlobalShortcutInfo>

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingReply>

#include <array>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
const QString service = u"org.kde.kglobalaccel"_s;
const QString path = u"/kglobalaccel"_s;
const QString interface = u"org.kde.KGlobalAccel"_s;

// A sequence as it goes through D-Bus: always four keys, where 0 is none.
struct SentKeys {
    std::array<int, 4> keys{};
};
QDBusArgument &operator<<(QDBusArgument &argument, const SentKeys &sent)
{
    argument.beginStructure();
    argument.beginArray(QMetaType::fromType<int>());
    for (const int key : sent.keys) {
        argument << key;
    }
    argument.endArray();
    argument.endStructure();
    return argument;
}
const QDBusArgument &operator>>(const QDBusArgument &argument, SentKeys &sent)
{
    argument.beginStructure();
    argument.beginArray();
    for (int &key : sent.keys) {
        if (!argument.atEnd()) {
            argument >> key;
        }
    }
    argument.endArray();
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}
} // namespace

KdeShortcutRegistry::KdeShortcutRegistry(QObject *parent) : ShortcutRegistry(parent)
{
    qDBusRegisterMetaType<SentKeys>();
    qDBusRegisterMetaType<QList<SentKeys>>();
    QDBusConnection::sessionBus().connect(service, path, interface, u"yourShortcutsChanged"_s, this,
                                          SLOT(onChanged(QDBusMessage)));
}

bool KdeShortcutRegistry::isAvailable() const
{
    const QDBusConnectionInterface *bus = QDBusConnection::sessionBus().interface();
    return bus && bus->isServiceRegistered(service);
}

bool KdeShortcutRegistry::has(const ShortcutAction &action) const
{
    return isAvailable() && KGlobalAccel::isComponentActive(action.component);
}

QList<QKeySequence> KdeShortcutRegistry::keys(const ShortcutAction &action) const
{
    return isAvailable() ? KGlobalAccel::self()->globalShortcut(action.component, action.name) : QList<QKeySequence>();
}

// All questions first, and then the answers.
QList<QList<QKeySequence>> KdeShortcutRegistry::keysOfAll(const QList<ShortcutAction> &actions) const
{
    QList<QList<QKeySequence>> result(actions.size());
    if (!isAvailable()) {
        return result;
    }
    QList<QDBusPendingReply<QList<SentKeys>>> replies;
    for (const ShortcutAction &action : actions) {
        QDBusMessage call = QDBusMessage::createMethodCall(service, path, interface, u"shortcutKeys"_s);
        call << QStringList{action.component, action.name, QString(), QString()};
        replies.append(QDBusConnection::sessionBus().asyncCall(call));
    }
    for (qsizetype i = 0; i < replies.size(); ++i) {
        replies[i].waitForFinished();
        const QList<SentKeys> sent = replies[i].isValid() ? replies[i].value() : QList<SentKeys>();
        for (const SentKeys &one : sent) {
            result[i].append(QKeySequence(one.keys[0], one.keys[1], one.keys[2], one.keys[3]));
        }
    }
    return result;
}

void KdeShortcutRegistry::setKeys(const ShortcutAction &action, const QList<QKeySequence> &keys)
{
    QList<SentKeys> sent;
    for (const QKeySequence &sequence : keys) {
        KGlobalAccel::stealShortcutSystemwide(sequence);
        sent.append(SentKeys{.keys = {sequence[0].toCombined()}});
    }
    QDBusMessage call = QDBusMessage::createMethodCall(service, path, interface, u"setForeignShortcutKeys"_s);
    call << QStringList{action.component, action.name, QString(), QString()} << QVariant::fromValue(sent);
    QDBusConnection::sessionBus().asyncCall(call);
}

ShortcutOwner KdeShortcutRegistry::owner(const QKeySequence &key) const
{
    const QList<KGlobalShortcutInfo> owners =
        isAvailable() ? KGlobalAccel::globalShortcutsByKey(key) : QList<KGlobalShortcutInfo>();
    if (owners.isEmpty()) {
        return {};
    }
    const KGlobalShortcutInfo &first = owners.constFirst();
    return {.action = {.component = first.componentUniqueName(), .name = first.uniqueName()},
            .title = first.friendlyName()};
}

void KdeShortcutRegistry::onChanged(const QDBusMessage &message)
{
    const QStringList action = message.arguments().value(0).toStringList();
    if (action.size() >= 2) {
        Q_EMIT changed({.component = action[0], .name = action[1]});
    }
}
} // namespace Orla
