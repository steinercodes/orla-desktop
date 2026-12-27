#include "compositor_parts.h"

#include "compositor_config.h"

#include <KConfigGroup>

#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>

#include <functional>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
QStringList wantedParts()
{
    const auto config = openCompositorConfig(u"kwinrc"_s);
    config->reparseConfiguration();
    const KConfigGroup plugins = config->group(u"Plugins"_s);
    QStringList wanted{u"orla-corners"_s, u"orla-overview"_s};
    wanted.removeIf([&plugins](const QString &part) { return !plugins.readEntry(part + "Enabled"_L1, true); });
    return wanted;
}

// Nothing is said when KWin does not answer.
void read(const QDBusConnection &bus, QObject *receiver, const QString &path, const QString &interface,
          const QString &property, const std::function<void(const QVariant &)> &take)
{
    QDBusMessage question =
        QDBusMessage::createMethodCall(u"org.kde.KWin"_s, path, u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
    question.setArguments({interface, property});
    question.setAutoStartService(false);
    const auto *asked = new QDBusPendingCallWatcher(bus.asyncCall(question), receiver);
    QObject::connect(asked, &QDBusPendingCallWatcher::finished, receiver, [take](QDBusPendingCallWatcher *watcher) {
        watcher->deleteLater();
        const QDBusPendingReply<QDBusVariant> answer = *watcher;
        if (!answer.isError()) {
            take(answer.value().variant());
        }
    });
}
} // namespace

CompositorParts::CompositorParts(const QDBusConnection &bus, QObject *parent) : QObject(parent), m_bus(bus) {}

void CompositorParts::look()
{
    const auto lookAt = [this](const QVariant &loaded) {
        QStringList parts = wantedParts();
        parts.removeIf([known = loaded.toStringList()](const QString &part) { return known.contains(part); });
        if (parts.isEmpty()) {
            return;
        }
        // Without a graphics card that can do it, no effect is there, and an update does not help.
        read(m_bus, this, u"/Compositor"_s, u"org.kde.kwin.Compositing"_s, u"compositingType"_s,
             [this, parts](const QVariant &type) {
                 if (type.toString().startsWith("gl"_L1)) {
                     Q_EMIT missing(parts);
                 }
             });
    };
    read(m_bus, this, u"/Effects"_s, u"org.kde.kwin.Effects"_s, u"loadedEffects"_s, lookAt);
}
} // namespace Orla
