#include "pairing_questions.h"

#include "pending_call.h"

#include <QDBusConnectionInterface>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QQmlEngine>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto service = "org.bluez"_L1;
constexpr auto agentPath = "/org/orla/PairingAgent"_L1;
constexpr auto deviceInterface = "org.bluez.Device1"_L1;
constexpr auto rejected = "org.bluez.Error.Rejected"_L1;
constexpr uint largestCode = 999'999;
constexpr qsizetype longestCode = 16; // Of a device from before Bluetooth 2.1.

// As every device shows it.
QString sixDigits(uint code)
{
    return u"%1"_s.arg(code, 6, 10, '0'_L1);
}
} // namespace

PairingQuestions::PairingQuestions(const QDBusConnection &bus, QObject *parent)
    : QObject(parent), m_bus(bus), m_tree(bus, service, u"/"_s)
{
    new PairingAgentAdaptor(this);
    if (!m_bus.isConnected() || !m_bus.registerObject(agentPath, this, QDBusConnection::ExportAdaptors)) {
        return;
    }
    connect(&m_tree, &ObjectTree::changed, this, &PairingQuestions::treeChanged);
    auto *watcher = new QDBusServiceWatcher(service, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                m_question = {};
                Q_EMIT changed();
                m_owner.clear();
                if (!owner.isEmpty()) {
                    enlist(owner);
                }
            });
    whenAnswered(m_bus.interface()->asyncCall(u"GetNameOwner"_s, QString(service)), this,
                 [this](const QDBusPendingCall &answer) {
                     if (const QDBusPendingReply<QString> owner = answer; !owner.isError() && m_owner.isEmpty()) {
                         enlist(owner.value());
                     }
                 });
}

PairingQuestions *PairingQuestions::create(QQmlEngine *engine, QJSEngine *)
{
    return new PairingQuestions(QDBusConnection::systemBus(), engine);
}

// BlueZ forgets the agent by itself when this program ends.
void PairingQuestions::enlist(const QString &owner)
{
    m_owner = owner;
    const auto agent = QVariant::fromValue(QDBusObjectPath(agentPath));
    const auto manager = u"org.bluez.AgentManager1"_s;
    whenAnswered(m_tree.call(u"/org/bluez"_s, manager, u"RegisterAgent"_s, {agent, u"KeyboardDisplay"_s}), this,
                 [this, agent, manager](const QDBusPendingCall &answer) {
                     if (!answer.isError()) {
                         (void)m_tree.call(u"/org/bluez"_s, manager, u"RequestDefaultAgent"_s, {agent});
                     }
                 });
}

QString PairingQuestions::device() const
{
    return m_tree.value(m_question.path, deviceInterface, u"Alias"_s).toString().simplified();
}

void PairingQuestions::treeChanged()
{
    if (m_question.kind.isEmpty()) {
        return;
    }
    // Nobody waits for an answer to a code that is only shown.
    if (!m_tree.has(m_question.path, deviceInterface) ||
        (m_question.kind == "show"_L1 && m_tree.value(m_question.path, deviceInterface, u"Paired"_s).toBool())) {
        m_question = {};
    }
    Q_EMIT changed();
}

void PairingQuestions::ask(const Question &question)
{
    const QDBusMessage &message = question.message;
    message.setDelayedReply(true);
    if (m_owner.isEmpty() || message.service() != m_owner) {
        m_bus.send(message.createErrorReply(QDBusError::AccessDenied, u"Only BlueZ may ask"_s));
        return;
    }
    const bool shows = question.kind == "show"_L1;
    if (!m_question.kind.isEmpty() && !(m_question.kind == "show"_L1 && shows)) {
        // One at a time, so that nobody answers to one thinking of another.
        m_bus.send(message.createErrorReply(rejected, u"There is another question"_s));
        return;
    }
    m_question = question;
    if (shows) {
        m_bus.send(message.createReply());
    }
    Q_EMIT changed();
}

void PairingQuestions::cancel(const QDBusMessage &message)
{
    if (!m_owner.isEmpty() && message.service() == m_owner) {
        m_question = {};
        Q_EMIT changed();
    }
}

void PairingQuestions::finish(const QDBusMessage &answer)
{
    m_question = {};
    m_bus.send(answer);
    Q_EMIT changed();
}

void PairingQuestions::accept(const QString &code)
{
    const QDBusMessage message = m_question.message;
    if (m_question.kind.isEmpty() || m_question.kind == "show"_L1) {
        m_question = {};
        Q_EMIT changed();
    } else if (m_question.kind != "write"_L1) {
        finish(message.createReply());
    } else if (!m_question.numeric) {
        if (!code.isEmpty()) {
            finish(message.createReply(code.left(longestCode)));
        }
    } else {
        bool valid = false;
        const uint number = code.toUInt(&valid);
        if (valid && number <= largestCode) {
            finish(message.createReply(number));
        }
    }
}

void PairingQuestions::refuse()
{
    if (m_question.kind.isEmpty()) {
        return;
    }
    // Before the answer, so that whoever began it hears that the person gave up, and not that the device did not want
    // to.
    (void)m_tree.call(m_question.path, deviceInterface, u"CancelPairing"_s);
    if (m_question.kind == "show"_L1) {
        m_question = {};
        Q_EMIT changed();
    } else {
        finish(m_question.message.createErrorReply(rejected, u"The person refused it"_s));
    }
}

PairingAgentAdaptor::PairingAgentAdaptor(PairingQuestions *questions)
    : QDBusAbstractAdaptor(questions), m_questions(questions)
{
}

void PairingAgentAdaptor::Release() {}

QString PairingAgentAdaptor::RequestPinCode(const QDBusObjectPath &device, const QDBusMessage &message)
{
    m_questions->ask({.kind = u"write"_s, .path = device.path(), .message = message});
    return {};
}

void PairingAgentAdaptor::DisplayPinCode(const QDBusObjectPath &device, const QString &code,
                                         const QDBusMessage &message)
{
    m_questions->ask({.kind = u"show"_s, .path = device.path(), .code = code, .message = message});
}

uint PairingAgentAdaptor::RequestPasskey(const QDBusObjectPath &device, const QDBusMessage &message)
{
    m_questions->ask({.kind = u"write"_s, .path = device.path(), .numeric = true, .message = message});
    return 0;
}

void PairingAgentAdaptor::DisplayPasskey(const QDBusObjectPath &device, uint code, ushort /*entered*/,
                                         const QDBusMessage &message)
{
    m_questions->ask({.kind = u"show"_s, .path = device.path(), .code = sixDigits(code), .message = message});
}

void PairingAgentAdaptor::RequestConfirmation(const QDBusObjectPath &device, uint code, const QDBusMessage &message)
{
    m_questions->ask({.kind = u"compare"_s, .path = device.path(), .code = sixDigits(code), .message = message});
}

void PairingAgentAdaptor::RequestAuthorization(const QDBusObjectPath &device, const QDBusMessage &message)
{
    m_questions->ask({.kind = u"allow"_s, .path = device.path(), .message = message});
}

void PairingAgentAdaptor::AuthorizeService(const QDBusObjectPath &device, const QString & /*uuid*/,
                                           const QDBusMessage &message)
{
    m_questions->ask({.kind = u"allow"_s, .path = device.path(), .message = message});
}

void PairingAgentAdaptor::Cancel(const QDBusMessage &message)
{
    m_questions->cancel(message);
}
} // namespace Orla
