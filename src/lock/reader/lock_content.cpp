#include "lock_content.h"

#include "pending_call.h"

#include <QBuffer>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QImageReader>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlEngine>
#include <QQuickImageProvider>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto service = "org.orla.Shell"_L1;
constexpr auto path = "/org/orla/Lock"_L1;
constexpr auto lockInterface = "org.orla.Lock"_L1;

QDBusMessage message(QLatin1StringView method)
{
    QDBusMessage result = QDBusMessage::createMethodCall(service, path, lockInterface, method);
    result.setAutoStartService(false);
    return result;
}

// On one line, and without what would change the direction of the texts around it.
QString readLine(const QJsonValue &value)
{
    QString text = value.toString().left(4 * LockContent::longestText);
    text.removeIf([](QChar letter) {
        return letter.category() == QChar::Other_Format || letter.category() == QChar::Other_PrivateUse;
    });
    return text.simplified().left(LockContent::longestText);
}

QImage readPicture(const QJsonValue &value)
{
    const QString text = value.toString();
    if (text.isEmpty() || text.size() > LockContent::longestPicture * 4 / 3 + 4) {
        return {};
    }
    QByteArray bytes = QByteArray::fromBase64(text.toLatin1());
    QBuffer buffer(&bytes);
    if (!buffer.open(QIODevice::ReadOnly)) {
        return {};
    }
    QImageReader reader(&buffer, "png");
    const QSize size = reader.size();
    constexpr int most = LockContent::biggestPicture;
    return size.isValid() && size.width() <= most && size.height() <= most ? reader.read() : QImage();
}

// The names of symbols and icons go to paths of the module.
QString readName(const QJsonValue &value)
{
    const QString text = value.toString();
    const bool plain = text.size() <= 40 && std::ranges::all_of(text, [](QChar letter) {
                           return (letter >= u'a' && letter <= u'z') || (letter >= u'A' && letter <= u'Z') ||
                                  (letter >= u'0' && letter <= u'9') || letter == u'-';
                       });
    return plain ? text : QString();
}

class LockPictures : public QQuickImageProvider
{
public:
    explicit LockPictures(const LockContent &content)
        : QQuickImageProvider(QQuickImageProvider::Image), m_content(content)
    {
    }

    QImage requestImage(const QString &id, QSize *size, const QSize &) override
    {
        const QImage image = m_content.picture(id);
        if (size) {
            *size = image.size();
        }
        return image;
    }

private:
    const LockContent &m_content;
};
} // namespace

LockContent::LockContent(const QDBusConnection &bus, QObject *parent) : QObject(parent), m_bus(bus)
{
    auto *watcher = new QDBusServiceWatcher(service, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, &LockContent::ask);
    m_bus.connect(service, path, lockInterface, u"ContentChanged"_s, this, SLOT(ask()));
    if (m_bus.isConnected()) {
        ask();
    }
}

LockContent *LockContent::create(QQmlEngine *engine, QJSEngine *)
{
    auto *content = new LockContent(QDBusConnection::sessionBus(), engine);
    engine->addImageProvider(u"orla-lock"_s, new LockPictures(*content));
    return content;
}

void LockContent::ask()
{
    whenAnswered(m_bus.asyncCall(message("Content"_L1), patience), this,
                 [this, question = ++m_question](const QDBusPendingCall &answer) {
                     if (question == m_question) {
                         const QDBusPendingReply<QString> reply = answer;
                         read(reply.isError() ? QString() : reply.value());
                     }
                 });
}

void LockContent::act(const QString &action)
{
    m_bus.asyncCall(message("Act"_L1) << action, patience);
}

void LockContent::read(const QString &answer)
{
    const QJsonObject all =
        answer.size() <= longestAnswer ? QJsonDocument::fromJson(answer.toUtf8()).object() : QJsonObject();
    m_notices.clear();
    m_pictures.clear();
    const QJsonArray notices = all.value("notices"_L1).toArray();
    for (const auto &one : notices) {
        const QJsonObject notice = one.toObject();
        const QString title = readLine(notice.value("title"_L1));
        const QString id = notice.value("id"_L1).toString();
        if (m_notices.size() == mostNotices || title.isEmpty() || id.size() > longestText) {
            continue;
        }
        QVariantMap card{{u"id"_s, id},
                         {u"title"_s, title},
                         {u"body"_s, readLine(notice.value("body"_L1))},
                         {u"moment"_s, readLine(notice.value("moment"_L1))},
                         {u"own"_s, readName(notice.value("own"_L1))}};
        if (const QImage image = readPicture(notice.value("picture"_L1)); !image.isNull()) {
            // Another name for another answer, because QML keeps the pictures by their names.
            const QString place = u"%1-%2"_s.arg(m_question).arg(m_notices.size());
            m_pictures.insert(place, image);
            card.insert(u"picture"_s, place);
        }
        m_notices.append(card);
    }
    m_unread = std::max(0, all.value("unread"_L1).toInt());

    m_next.clear();
    const QJsonObject next = all.value("next"_L1).toObject();
    if (const QString title = readLine(next.value("title"_L1)); !title.isEmpty()) {
        m_next = {{u"title"_s, title}, {u"when"_s, readLine(next.value("when"_L1))}};
    }
    m_media.clear();
    const QJsonObject media = all.value("media"_L1).toObject();
    if (const QString title = readLine(media.value("title"_L1)); !title.isEmpty()) {
        m_media = {{u"title"_s, title},
                   {u"by"_s, readLine(media.value("by"_L1))},
                   {u"playing"_s, media.value("playing"_L1).toBool()},
                   {u"next"_s, media.value("next"_L1).toBool()},
                   {u"previous"_s, media.value("previous"_L1).toBool()}};
    }
    m_indicators.clear();
    const QJsonArray indicators = all.value("indicators"_L1).toArray();
    for (const auto &one : indicators) {
        const QJsonObject indicator = one.toObject();
        const QString symbol = readName(indicator.value("symbol"_L1));
        const QString text = readLine(indicator.value("text"_L1)).left(12);
        if (m_indicators.size() < mostIndicators && !(symbol.isEmpty() && text.isEmpty())) {
            m_indicators.append(QVariantMap{
                {u"symbol"_s, symbol}, {u"text"_s, text}, {u"name"_s, readLine(indicator.value("name"_L1))}});
        }
    }
    m_actions.clear();
    const QJsonArray actions = all.value("actions"_L1).toArray();
    for (const QString &known : {u"suspend"_s, u"restart"_s, u"turnOff"_s}) {
        if (actions.contains(known)) {
            m_actions.append(known);
        }
    }
    m_hasWindows = all.value("hasWindows"_L1).toBool();
    m_trouble.clear();
    const QJsonObject trouble = all.value("trouble"_L1).toObject();
    if (const QString title = readLine(trouble.value("title"_L1)); !title.isEmpty()) {
        m_trouble = {{u"title"_s, title},
                     {u"text"_s, readLine(trouble.value("text"_L1))},
                     {u"number"_s, std::max(1, trouble.value("number"_L1).toInt())}};
    }
    Q_EMIT changed();
}
} // namespace Orla
