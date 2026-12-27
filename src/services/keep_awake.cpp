#include "keep_awake.h"

#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusServiceWatcher>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto service = "org.kde.Solid.PowerManagement.PolicyAgent"_L1;
constexpr auto path = "/org/kde/Solid/PowerManagement/PolicyAgent"_L1;
constexpr uint changeScreen = 4;
} // namespace

class KeepAwakeAdaptor : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.kde.Solid.PowerManagement.PolicyAgent")

public:
    explicit KeepAwakeAdaptor(KeepAwake *owner) : QObject(owner), m_owner(owner) {}

public Q_SLOTS:
    [[nodiscard]] uint AddInhibition(uint policies, const QString & /*program*/, const QString & /*reason*/)
    {
        const uint number = m_owner->add(message().service(), policies);
        if (number == 0) {
            sendErrorReply(QDBusError::LimitsExceeded, u"Too many requests"_s);
        }
        return number;
    }
    void ReleaseInhibition(uint number)
    {
        m_owner->release(message().service(), number);
    }
    [[nodiscard]] bool HasInhibition(uint policies) const
    {
        return m_owner->isActive() && (policies & changeScreen) != 0;
    }

private:
    KeepAwake *m_owner;
};

KeepAwake::KeepAwake(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_bus(bus),
      m_programs(new QDBusServiceWatcher({}, bus, QDBusServiceWatcher::WatchForUnregistration, this))
{
    connect(m_programs, &QDBusServiceWatcher::serviceUnregistered, this, &KeepAwake::forget);
    if (!m_bus.isConnected()) {
        return;
    }
    m_bus.registerObject(path, new KeepAwakeAdaptor(this), QDBusConnection::ExportAllSlots);
    // Another one that is already there does this work.
    m_bus.interface()->registerService(service, QDBusConnectionInterface::DontQueueService,
                                       QDBusConnectionInterface::DontAllowReplacement);
}

KeepAwake::~KeepAwake()
{
    m_bus.unregisterService(service);
    m_bus.unregisterObject(path);
}

KeepAwake *KeepAwake::create(QQmlEngine *engine, QJSEngine *)
{
    return new KeepAwake(QDBusConnection::sessionBus(), engine);
}

uint KeepAwake::add(const QString &program, uint policies)
{
    if (m_requests.size() >= most) {
        return 0;
    }
    const uint number = ++m_last;
    // Nothing in Orla suspends the computer or changes its profile on its own.
    if ((policies & changeScreen) != 0) {
        const bool before = isActive();
        m_requests.insert(number, program);
        if (!program.isEmpty()) {
            m_programs->addWatchedService(program);
        }
        if (!before) {
            Q_EMIT changed();
        }
    }
    return number;
}

void KeepAwake::release(const QString &program, uint number)
{
    if (const auto found = m_requests.constFind(number); found != m_requests.cend() && *found == program) {
        m_requests.erase(found);
        if (!isActive()) {
            Q_EMIT changed();
        }
    }
}

void KeepAwake::forget(const QString &program)
{
    m_programs->removeWatchedService(program);
    const bool before = isActive();
    m_requests.removeIf([&program](const auto &request) { return request.value() == program; });
    if (before && !isActive()) {
        Q_EMIT changed();
    }
}
} // namespace Orla

#include "keep_awake.moc"
