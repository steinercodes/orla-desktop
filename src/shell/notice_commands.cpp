#include "notice_commands.h"

#include "notice_book.h"
#include "notice_json.h"
#include "own_bus.h"

#include <QBuffer>
#include <QDBusError>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLoggingCategory>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcNotices, "orla.shell.notices")

namespace Orla
{
NoticeCommands::NoticeCommands(QDBusConnection bus, Notices *notices, QObject *parent)
    : QObject(parent), m_bus(std::move(bus)), m_notices(notices)
{
    m_teller.setSingleShot(true);
    connect(&m_teller, &QTimer::timeout, this, &NoticeCommands::Changed);
    connect(notices, &Notices::changed, &m_teller, qOverload<>(&QTimer::start));
    // Before its name, so that whoever waits for it finds everything there.
    if (!m_bus.registerObject(QString::fromLatin1(NoticeBook::path), this,
                              QDBusConnection::ExportScriptableSlots | QDBusConnection::ExportScriptableSignals) ||
        !m_bus.registerService(QString::fromLatin1(NoticeBook::service))) {
        qCWarning(lcNotices) << "Other programs cannot see the notices:" << m_bus.lastError().message();
    }
}

NoticeCommands::~NoticeCommands()
{
    m_bus.unregisterService(QString::fromLatin1(NoticeBook::service));
    m_bus.unregisterObject(QString::fromLatin1(NoticeBook::path));
}

NoticeCommands *NoticeCommands::create(QQmlEngine *engine, QJSEngine *)
{
    return new NoticeCommands(ownBus(), engine->singletonInstance<Notices *>("Orla.Services", "Notices"), engine);
}

QString NoticeCommands::List() const
{
    const QJsonObject state{{u"serving"_s, m_notices->isServing()},
                            {u"notices"_s, noticesToJson(m_notices->all()->items(), NoticeParts::All)}};
    return QString::fromUtf8(QJsonDocument(state).toJson(QJsonDocument::Compact));
}

QByteArray NoticeCommands::Picture(const QString &id) const
{
    QByteArray result;
    if (const QImage picture = m_notices->picture(id); !picture.isNull()) {
        QBuffer buffer(&result);
        buffer.open(QIODevice::WriteOnly);
        picture.save(&buffer, "png");
    }
    return result;
}

void NoticeCommands::SetRead(const QString &id, bool read)
{
    m_notices->setRead(id, read);
}

void NoticeCommands::ReadAll()
{
    m_notices->readAll();
}

void NoticeCommands::Remove(const QString &id)
{
    m_notices->remove(id);
}

void NoticeCommands::Clear()
{
    m_notices->clear();
}

void NoticeCommands::Open(const QString &id, const QString &activationToken)
{
    if (!m_notices->named(id).id.isEmpty()) {
        Q_EMIT openRequested(id, activationToken);
    }
}

void NoticeCommands::Choose(const QString &id, const QString &action, const QString &activationToken)
{
    if (!m_notices->named(id).id.isEmpty()) {
        Q_EMIT choiceRequested(id, action, activationToken);
    }
}
} // namespace Orla
