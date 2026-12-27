#include "kde_shortcut_registry.h"

#include <KGlobalAccel>
#include <KGlobalShortcutInfo>

#include <QAction>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>

using namespace Qt::StringLiterals;

namespace orla::proof {

bool KdeShortcutRegistry::isAvailable() const
{
    const QDBusConnectionInterface *bus = QDBusConnection::sessionBus().interface();
    return bus && bus->isServiceRegistered(u"org.kde.kglobalaccel"_s);
}

QStringList KdeShortcutRegistry::owners(const QKeySequence &sequence) const
{
    QStringList names;
    const QList<KGlobalShortcutInfo> shortcuts = KGlobalAccel::globalShortcutsByKey(sequence);
    for (const KGlobalShortcutInfo &shortcut : shortcuts) {
        if (shortcut.componentUniqueName() != QCoreApplication::applicationName()) {
            names.append(shortcut.componentUniqueName() + u": "_s + shortcut.uniqueName());
        }
    }
    return names;
}

bool KdeShortcutRegistry::bind(QAction &action, const QKeySequence &sequence)
{
    // Without autoloading, a previous run cannot decide which keys this one gets.
    return KGlobalAccel::self()->setShortcut(&action, {sequence}, KGlobalAccel::NoAutoloading)
        && KGlobalAccel::self()->shortcut(&action).contains(sequence);
}

} // namespace orla::proof
