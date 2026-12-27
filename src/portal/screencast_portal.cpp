#include "screencast_portal.h"

#include <QDBusConnection>
#include <QDBusMetaType>
#include <QDBusServiceWatcher>
#include <QGuiApplication>
#include <QLoggingCategory>
#include <QScreen>

#include <algorithm>
#include <bit>
#include <utility>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcShare, "orla.portal.share")

namespace Orla
{
namespace
{
constexpr uint monitor = std::to_underlying(ChoiceKind::Monitor);
constexpr uint allKinds = monitor + std::to_underlying(ChoiceKind::Window);

QVariantMap streamProperties(const Choice &choice, quint64 serial)
{
    QVariantMap properties{{u"source_type"_s, uint(std::to_underlying(choice.kind))}};
    if (serial != 0) {
        properties.insert(u"pipewire-serial"_s, serial);
    }
    const QList<QScreen *> screens = QGuiApplication::screens();
    const auto screen = std::ranges::find(screens, choice.id, &QScreen::name);
    if (choice.kind == ChoiceKind::Monitor && screen != screens.cend()) {
        properties.insert(u"position"_s, (*screen)->geometry().topLeft());
        properties.insert(u"size"_s, (*screen)->geometry().size());
    }
    return properties;
}
} // namespace

QDBusArgument &operator<<(QDBusArgument &argument, const StreamDescription &stream)
{
    argument.beginStructure();
    argument << stream.node << stream.properties;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, StreamDescription &stream)
{
    argument.beginStructure();
    argument >> stream.node >> stream.properties;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}

ScreenCastPortal::ScreenCastPortal(ConsentQueue &queue, Choices &choices, ActiveShares &shares, QObject *parent)
    : QDBusAbstractAdaptor(parent), m_queue(queue), m_choices(choices), m_active(shares)
{
    qDBusRegisterMetaType<StreamDescription>();
    qDBusRegisterMetaType<QList<StreamDescription>>();
    connect(&m_active, &ActiveShares::stopRequested, this, [this](const QString &path) {
        if (const auto share = m_shares.constFind(path); share != m_shares.cend()) {
            share->session->end();
        }
    });
    // Without the portal service, no application could end what it sees.
    auto *service = new QDBusServiceWatcher(u"org.freedesktop.portal.Desktop"_s, QDBusConnection::sessionBus(),
                                            QDBusServiceWatcher::WatchForUnregistration, this);
    connect(service, &QDBusServiceWatcher::serviceUnregistered, this, [this] {
        const QHash<QString, Share> open = m_shares;
        for (const Share &share : open) {
            share.session->end();
        }
    });
}

ScreenCastPortal::~ScreenCastPortal() = default;

uint ScreenCastPortal::availableSourceTypes() const
{
    return m_caster.isActive() ? allKinds : 0;
}

uint ScreenCastPortal::availableCursorModes() const
{
    using Cursor = ScreenCaster::Cursor;
    return uint(std::to_underlying(Cursor::Hidden)) | std::to_underlying(Cursor::Embedded) |
           std::to_underlying(Cursor::Metadata);
}

void ScreenCastPortal::CreateSession(const QDBusObjectPath & /*handle*/, const QDBusObjectPath &sessionHandle,
                                     const QString & /*application*/, const QVariantMap & /*options*/, uint &response,
                                     QVariantMap &results)
{
    const QString path = sessionHandle.path();
    if (m_shares.contains(path)) {
        response = std::to_underlying(PortalResponse::Failed);
        return;
    }
    auto *session = new PortalSession(sessionHandle, this);
    connect(session, &PortalSession::ended, this, [this, path] { forget(path); });
    m_shares[path].session = session;
    results.insert(u"session_id"_s, path);
    response = std::to_underlying(PortalResponse::Success);
}

void ScreenCastPortal::SelectSources(const QDBusObjectPath & /*handle*/, const QDBusObjectPath &sessionHandle,
                                     const QString & /*application*/, const QVariantMap &options, uint &response,
                                     QVariantMap & /*results*/)
{
    response = std::to_underlying(PortalResponse::Failed);
    const auto share = m_shares.find(sessionHandle.path());
    if (share == m_shares.end() || share->isStarted) {
        return;
    }
    const uint kinds = options.value(u"types"_s, monitor).toUInt();
    const uint cursor = options.value(u"cursor_mode"_s, std::to_underlying(ScreenCaster::Cursor::Hidden)).toUInt();
    const bool oneKnownCursor = (cursor & availableCursorModes()) == cursor && std::has_single_bit(cursor);
    if ((kinds & allKinds) == 0 || !oneKnownCursor) {
        return;
    }
    share->kinds = ChoiceKinds::fromInt(static_cast<ChoiceKinds::Int>(kinds & allKinds));
    share->cursor = static_cast<ScreenCaster::Cursor>(cursor);
    response = std::to_underlying(PortalResponse::Success);
}

void ScreenCastPortal::Start(const QDBusObjectPath &handle, const QDBusObjectPath &sessionHandle,
                             const QString &application, const QString & /*parentWindow*/,
                             const QVariantMap & /*options*/, const QDBusMessage &message, uint & /*response*/,
                             QVariantMap & /*results*/)
{
    auto *request = new PortalRequest(handle, message, this);
    const QString path = sessionHandle.path();
    const auto share = m_shares.find(path);
    if (share == m_shares.end() || share->isStarted || !m_caster.isActive()) {
        request->reply(PortalResponse::Failed);
        return;
    }
    share->isStarted = true;
    const ChoiceKinds kinds = share->kinds;
    const QString name = m_choices.nameOf(application);
    const ConsentQuestion question{
        .asker = application,
        .title = tr("%1 wants to see your screen").arg(name),
        .body = tr("Choose what to show. It goes on seeing it until you stop."),
        .acceptText = tr("Share"),
        .rejectText = tr("Cancel"),
        .kinds = kinds,
    };
    const auto id = m_queue.ask(question, [this, request, path, name, kinds](const ConsentQueue::Reply &reply) {
        const auto choice = m_choices.find(reply.choice, kinds);
        if (reply.answer == ConsentAnswer::Accepted && choice && m_shares.contains(path)) {
            openStream(path, name, *choice, request);
            return;
        }
        request->reply(reply.answer == ConsentAnswer::Accepted ? PortalResponse::Failed : PortalResponse::Cancelled);
    });
    connect(request, &PortalRequest::closed, this, [this, id] { m_queue.withdraw(id); });
    connect(share->session, &PortalSession::ended, request, [this, id] { m_queue.withdraw(id); });
}

void ScreenCastPortal::openStream(const QString &path, const QString &name, const Choice &choice,
                                  PortalRequest *request)
{
    const std::shared_ptr<ScreenStream> stream = m_caster.start(choice, m_shares[path].cursor);
    if (!stream) {
        request->reply(PortalResponse::Failed);
        return;
    }
    m_shares[path].stream = stream;
    // Before KWin answered: there is nothing to give any more, and the program still waits for an answer.
    PortalSession *session = m_shares[path].session;
    connect(session, &PortalSession::ended, request, [request] { request->reply(PortalResponse::Cancelled); });
    connect(request, &PortalRequest::closed, session, [session, request] {
        session->end();
        request->deleteLater();
    });
    connect(stream.get(), &ScreenStream::created, request,
            [this, request, path, name, choice](uint node, quint64 serial) {
                m_active.add({.id = path, .application = name, .source = choice.name});
                const QList<StreamDescription> streams{{.node = node, .properties = streamProperties(choice, serial)}};
                // Nothing is remembered, whatever the application asked for.
                request->reply(PortalResponse::Success,
                               {{u"streams"_s, QVariant::fromValue(streams)}, {u"persist_mode"_s, 0U}});
            });
    // The stream may not be deleted by its own signal, so the session ends in the next pass of the event loop.
    connect(
        stream.get(), &ScreenStream::ended, session,
        [session](const QString &error) {
            if (!error.isEmpty()) {
                qCWarning(lcShare) << "KWin refused to share:" << error;
            }
            session->end();
        },
        Qt::QueuedConnection);
    connect(stream.get(), &ScreenStream::ended, request, [request] { request->reply(PortalResponse::Failed); });
}

void ScreenCastPortal::forget(const QString &path)
{
    m_active.remove(path);
    m_shares.remove(path);
}
} // namespace Orla
