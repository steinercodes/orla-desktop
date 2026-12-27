#include "compositor_config.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDir>

using namespace Qt::StringLiterals;

namespace Orla
{
KSharedConfig::Ptr openCompositorConfig(const QString &file)
{
    const QString directory = qEnvironmentVariable("ORLA_COMPOSITOR_CONFIG");
    return KSharedConfig::openConfig(QDir::isAbsolutePath(directory) ? directory + u'/' + file : file,
                                     KConfig::NoGlobals);
}

void tellCompositor(const QString &file, const QString &group, const QStringList &keys)
{
    using Changes = QHash<QString, QByteArrayList>;
    qDBusRegisterMetaType<QByteArrayList>();
    qDBusRegisterMetaType<Changes>();
    QByteArrayList names;
    for (const QString &key : keys) {
        names.append(key.toUtf8());
    }
    QDBusMessage signal = QDBusMessage::createSignal(u'/' + file, u"org.kde.kconfig.notify"_s, u"ConfigChanged"_s);
    signal.setArguments({QVariant::fromValue(Changes{{group, names}})});
    QDBusConnection::sessionBus().send(signal);
}
} // namespace Orla
