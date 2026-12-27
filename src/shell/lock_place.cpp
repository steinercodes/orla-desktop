#include "lock_place.h"

#include "icon_provider.h"
#include "own_bus.h"

#include <QBuffer>
#include <QDBusError>
#include <QJSValue>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QPixmap>

using namespace Qt::StringLiterals;

Q_DECLARE_LOGGING_CATEGORY(lcShell)

namespace Orla
{
LockPlace::LockPlace(QObject *parent) : QObject(parent)
{
    // The shell has its name by ShellCommands.
    QDBusConnection bus = ownBus();
    if (!bus.registerObject(u"/org/orla/Lock"_s, this,
                            QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals)) {
        qCWarning(lcShell) << "The lock screen cannot ask the shell:" << bus.lastError().message();
    }
}

void LockPlace::setContent(const QVariantMap &content)
{
    QVariantMap plain = content;
    for (QVariant &value : plain) {
        // What a property of QML had is still an object of JavaScript, which JSON does not know.
        if (value.metaType() == QMetaType::fromType<QJSValue>()) {
            value = value.value<QJSValue>().toVariant();
        }
    }
    if (plain == m_content) {
        return;
    }
    m_content = plain;
    if (m_content.isEmpty()) {
        m_pictures.clear();
    }
    Q_EMIT changed();
    Q_EMIT ContentChanged();
}

QString LockPlace::Content()
{
    if (m_content.isEmpty()) {
        return {};
    }
    QVariantMap told = m_content;
    QVariantList notices;
    const QVariantList all = told.value(u"notices"_s).toList();
    for (const QVariant &one : all) {
        QVariantMap notice = one.toMap();
        const QString icon = notice.take(u"icon"_s).toString();
        if (!icon.isEmpty()) {
            notice.insert(u"picture"_s, picture(icon));
        }
        notices.append(notice);
    }
    told.insert(u"notices"_s, notices);
    return QString::fromUtf8(QJsonDocument(QJsonObject::fromVariantMap(told)).toJson(QJsonDocument::Compact));
}

QString LockPlace::picture(const QString &icon)
{
    const auto known = m_pictures.constFind(icon);
    if (known != m_pictures.cend()) {
        return *known;
    }
    const QPixmap drawn = IconProvider().requestPixmap(icon, nullptr, QSize(iconSize, iconSize));
    QByteArray bytes;
    QBuffer buffer(&bytes);
    // An application without an icon gives an empty image.
    if (drawn.width() > 1 && buffer.open(QIODevice::WriteOnly)) {
        drawn.save(&buffer, "PNG");
    }
    return *m_pictures.insert(icon, QString::fromLatin1(bytes.toBase64()));
}

void LockPlace::Act(const QString &action)
{
    if (m_content.isEmpty()) {
        if (calledFromDBus()) {
            sendErrorReply(QDBusError::AccessDenied, u"The session is not locked"_s);
        }
        return;
    }
    Q_EMIT acted(action);
}
} // namespace Orla
