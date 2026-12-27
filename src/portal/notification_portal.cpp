#include "notification_portal.h"

#include "notice_picture.h"

#include <QDBusArgument>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusPendingCall>
#include <QDBusUnixFileDescriptor>
#include <QDBusVariant>
#include <QImage>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto defaultAction = "default"_L1;
constexpr auto exported = "app."_L1; // The application has these on the bus, which also starts it.
constexpr qsizetype mostButtons = 8;
constexpr qsizetype longestId = 1000;
const QString keyPrefix = u"portal:"_s;

// (iiibiiay) of the standard of notices.
struct SentPicture {
    int width = 0;
    int height = 0;
    int rowLength = 0;
    bool hasAlpha = true;
    int bits = 8;
    int channels = 4;
    QByteArray pixels{};
};

QDBusArgument &operator<<(QDBusArgument &argument, const SentPicture &picture)
{
    argument.beginStructure();
    argument << picture.width << picture.height << picture.rowLength << picture.hasAlpha << picture.bits
             << picture.channels << picture.pixels;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, SentPicture &picture)
{
    argument.beginStructure();
    argument >> picture.width >> picture.height >> picture.rowLength >> picture.hasAlpha >> picture.bits >>
        picture.channels >> picture.pixels;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}

QVariant sentPicture(const QImage &image)
{
    static const QMetaType type = qDBusRegisterMetaType<SentPicture>();
    Q_UNUSED(type)
    const QImage plain = image.convertToFormat(QImage::Format_RGBA8888);
    return QVariant::fromValue(SentPicture{
        .width = plain.width(),
        .height = plain.height(),
        .rowLength = static_cast<int>(plain.bytesPerLine()),
        .pixels = QByteArray(reinterpret_cast<const char *>(plain.constBits()), plain.sizeInBytes()),
    });
}

// (sv): the kind of something and what it is.
std::pair<QString, QVariant> tagged(const QVariant &value)
{
    if (value.metaType() != QMetaType::fromType<QDBusArgument>()) {
        return {};
    }
    const auto argument = value.value<QDBusArgument>();
    if (argument.currentSignature() != "(sv)"_L1) {
        return {};
    }
    QString kind;
    QDBusVariant content;
    argument.beginStructure();
    argument >> kind >> content;
    argument.endStructure();
    return {kind, content.variant()};
}

void addIcon(const QVariant &icon, NoticeMessage &message)
{
    const bool isName = icon.metaType() == QMetaType::fromType<QString>();
    const auto [kind, content] = isName ? std::pair(QString(), QVariant()) : tagged(icon);
    if (isName) {
        message.icon = icon.toString();
    } else if (kind == "themed"_L1) {
        message.icon = content.toStringList().value(0);
    } else if (kind == "file-descriptor"_L1) {
        const auto file = content.value<QDBusUnixFileDescriptor>();
        const QImage picture =
            file.isValid() ? noticePictureFrom(u"/proc/self/fd/%1"_s.arg(file.fileDescriptor())) : QImage();
        if (!picture.isNull()) {
            message.hints.insert(u"image-data"_s, sentPicture(picture));
        }
    }
    // Any other text would be the way to a file of the person.
    if (message.icon.contains(u'/')) {
        message.icon.clear();
    }
}

QList<QVariantMap> buttonsOf(const QVariant &value)
{
    if (value.metaType() != QMetaType::fromType<QDBusArgument>()) {
        return value.value<QList<QVariantMap>>();
    }
    const auto argument = value.value<QDBusArgument>();
    return argument.currentSignature() == "aa{sv}"_L1 ? qdbus_cast<QList<QVariantMap>>(argument) : QList<QVariantMap>();
}

uchar urgencyOf(const QString &priority)
{
    return priority == "low"_L1 ? 0 : priority == "urgent"_L1 ? 2 : 1;
}

QString keyOf(const QString &application, const QString &id)
{
    return keyPrefix + application + u'\n' + id;
}
} // namespace

PortalNotice noticeOfPortal(const QString &application, const QString &name, const QVariantMap &notification)
{
    const auto text = [&notification](const QString &key) { return notification.value(key).toString(); };
    PortalNotice result{.message = {.name = name, .title = text(u"title"_s), .body = text(u"markup-body"_s)}};
    NoticeMessage &message = result.message;
    if (message.body.isEmpty()) {
        // This one has no marks, and the server takes some of them out.
        message.body = text(u"body"_s).toHtmlEscaped();
    }
    addIcon(notification.value(u"icon"_s), message);
    if (!application.isEmpty()) {
        message.hints.insert(u"desktop-entry"_s, application);
    }
    message.hints.insert(u"urgency"_s, QVariant::fromValue(urgencyOf(text(u"priority"_s))));
    if (text(u"sound"_s) == "silent"_L1) {
        message.hints.insert(u"suppress-sound"_s, true);
    }
    const QStringList ways = notification.value(u"display-hint"_s).toStringList();
    if (ways.contains("transient"_L1)) {
        message.hints.insert(u"transient"_s, true);
    } else if (ways.contains("tray"_L1)) {
        message.hints.insert(u"x-orla-only-list"_s, true);
    }
    if (ways.contains("persistent"_L1)) {
        message.hints.insert(u"resident"_s, true);
    }
    if (ways.contains("hide-on-lockscreen"_L1)) {
        message.hints.insert(u"x-orla-lock"_s, u"nothing"_s);
    } else if (ways.contains("hide-content-on-lockscreen"_L1)) {
        message.hints.insert(u"x-orla-lock"_s, u"sender"_s);
    }

    const auto add = [&result](const QString &key, const QString &label, const PortalAction &action) {
        result.message.actions << key << label;
        result.actions.insert(key, action);
    };
    if (const QString action = text(u"default-action"_s); !action.isEmpty()) {
        add(defaultAction, {}, {.name = action, .target = notification.value(u"default-action-target"_s)});
    }
    const QList<QVariantMap> buttons = buttonsOf(notification.value(u"buttons"_s));
    for (qsizetype i = 0; i < std::min(mostButtons, buttons.size()); ++i) {
        const QString label = buttons[i].value(u"label"_s).toString();
        const QString action = buttons[i].value(u"action"_s).toString();
        if (!label.isEmpty() && !action.isEmpty()) {
            add(u"button-%1"_s.arg(i), label, {.name = action, .target = buttons[i].value(u"target"_s)});
        }
    }
    return result;
}

NotificationPortal::NotificationPortal(NoticeMessenger &messenger, const Choices &choices, QObject *parent)
    : QDBusAbstractAdaptor(parent), m_messenger(messenger), m_choices(choices)
{
    connect(&m_messenger, &NoticeMessenger::chosen, this,
            [this](const QString &key, const QString &action, const QString &token) {
                if (const auto sent = m_sent.constFind(key); sent != m_sent.cend() && sent->actions.contains(action)) {
                    answer(*sent, sent->actions.value(action), token);
                }
            });
    connect(&m_messenger, &NoticeMessenger::gone, this, [this](const QString &key) { m_sent.remove(key); });
}

void NotificationPortal::AddNotification(const QString &application, const QString &id, const QVariantMap &notification)
{
    const QString key = keyOf(application, id);
    if (key.size() > longestId || (m_sent.size() >= NoticeMessenger::most && !m_sent.contains(key))) {
        return;
    }
    const PortalNotice notice = noticeOfPortal(application, m_choices.nameOf(application), notification);
    m_sent.insert(key, {.application = application, .id = id, .actions = notice.actions});
    m_messenger.send(key, notice.message);
}

void NotificationPortal::RemoveNotification(const QString &application, const QString &id)
{
    m_messenger.withdraw(keyOf(application, id));
}

void NotificationPortal::answer(const Sent &sent, const PortalAction &action, const QString &activationToken)
{
    QVariantMap platform;
    if (!activationToken.isEmpty()) {
        platform.insert(u"activation-token"_s, activationToken);
        platform.insert(u"desktop-startup-id"_s, activationToken);
    }
    QVariantList target;
    if (action.target.isValid()) {
        target.append(action.target);
    }
    if (!action.name.startsWith(exported) || sent.application.isEmpty()) {
        Q_EMIT ActionInvoked(sent.application, sent.id, action.name, target + QVariantList{platform});
        return;
    }
    // As in the specification of desktop entries.
    QString path = u'/' + sent.application;
    path.replace(u'.', u'/').replace(u'-', u'_');
    QDBusMessage message =
        QDBusMessage::createMethodCall(sent.application, path, u"org.freedesktop.Application"_s, u"ActivateAction"_s);
    message.setArguments({action.name.sliced(exported.size()), target, platform});
    QDBusConnection::sessionBus().asyncCall(message);
}
} // namespace Orla
