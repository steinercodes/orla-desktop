#include "permissions.h"

#include "account_identity.h"
#include "notice_text.h"
#include "pending_call.h"

#include <KUser>

#include <polkitqt1-agent-session.h>

#include <QDBusArgument>
#include <QDBusConnectionInterface>
#include <QDBusMetaType>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QLocale>
#include <QLoggingCategory>
#include <QQmlEngine>
#include <QRegularExpression>

#include <unistd.h>

#include <algorithm>

using namespace Qt::StringLiterals;

Q_LOGGING_CATEGORY(lcPermissions, "orla.permissions")

namespace Orla
{
namespace
{
constexpr auto service = "org.freedesktop.PolicyKit1"_L1;
constexpr auto authorityPath = "/org/freedesktop/PolicyKit1/Authority"_L1;
constexpr auto authorityInterface = "org.freedesktop.PolicyKit1.Authority"_L1;
constexpr auto agentPath = "/org/orla/PermissionAgent"_L1;
constexpr auto cancelled = "org.freedesktop.PolicyKit1.Error.Cancelled"_L1;
constexpr auto refused = "org.freedesktop.PolicyKit1.Error.Failed"_L1;
constexpr int longestMessage = 300;
constexpr int longestCommand = 200;
constexpr int longestPrompt = 80;

QString nameOfAccount(uint number)
{
    const KUser user{K_UID(number)};
    const QString name = user.property(KUser::FullName).toString().simplified();
    if (number == 0) {
        return Permissions::tr("Administrator of the system");
    }
    return name.isEmpty() ? user.loginName() : name;
}

// The usual question, which Orla has in better words. The system writes it in its own language.
bool asksForPassword(const QString &prompt)
{
    static const QRegularExpression usual(uR"(^\s*(password|senha)\s*:?\s*$)"_s,
                                          QRegularExpression::CaseInsensitiveOption);
    return usual.match(prompt).hasMatch();
}

// PAM writes for a terminal, where the answer comes after a colon.
QString withoutColon(const QString &prompt)
{
    return prompt.endsWith(u':') ? prompt.chopped(1).trimmed() : prompt;
}
} // namespace

QDBusArgument &operator<<(QDBusArgument &argument, const PermissionIdentity &identity)
{
    argument.beginStructure();
    argument << identity.kind << identity.details;
    argument.endStructure();
    return argument;
}

const QDBusArgument &operator>>(const QDBusArgument &argument, PermissionIdentity &identity)
{
    argument.beginStructure();
    argument >> identity.kind >> identity.details;
    argument.endStructure();
    return argument; // As Qt declares it. NOLINT(bugprone-return-const-ref-from-parameter)
}

Permissions::Permissions(const QDBusConnection &bus, bool enlists, QObject *parent) : QObject(parent), m_bus(bus)
{
    if (!enlists) {
        return;
    }
    qDBusRegisterMetaType<PermissionDetails>();
    qDBusRegisterMetaType<PermissionIdentity>();
    qDBusRegisterMetaType<QList<PermissionIdentity>>();
    new PermissionAgentAdaptor(this);
    if (!m_bus.isConnected() || !m_bus.registerObject(agentPath, this, QDBusConnection::ExportAdaptors)) {
        return;
    }
    auto *watcher = new QDBusServiceWatcher(service, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                // A new polkit knows nothing about the questions of the last one.
                m_requests.clear();
                leaveConversation();
                Q_EMIT changed();
                enlist(owner);
            });
    whenAnswered(m_bus.interface()->asyncCall(u"GetNameOwner"_s, QString(service)), this,
                 [this](const QDBusPendingCall &answer) {
                     if (const QDBusPendingReply<QString> owner = answer; !owner.isError()) {
                         enlist(owner.value());
                     } else {
                         // The system starts it when somebody wants it, and then the watcher tells.
                         m_bus.interface()->asyncCall(u"StartServiceByName"_s, QString(service), 0U);
                     }
                 });
}

Permissions::~Permissions()
{
    leaveConversation();
}

Permissions *Permissions::create(QQmlEngine *engine, QJSEngine *)
{
    // Never for the session of the computer while Orla is developed inside of it.
    const bool invented = qEnvironmentVariable("ORLA_SERVICE_MODE") == "mock"_L1;
    const bool own =
        qEnvironmentVariable("XDG_CURRENT_DESKTOP") == "Orla"_L1 && !qEnvironmentVariableIsSet("ORLA_DEVELOPMENT");
    return new Permissions(QDBusConnection::systemBus(), invented || own, engine);
}

// polkit forgets the agent by itself when this program ends.
void Permissions::enlist(const QString &owner)
{
    // Known before the first question can come.
    if (std::exchange(m_owner, owner) == owner || owner.isEmpty()) {
        return;
    }
    QDBusMessage call =
        QDBusMessage::createMethodCall(service, authorityPath, authorityInterface, u"RegisterAuthenticationAgent"_s);
    const PermissionIdentity session{.kind = u"unix-session"_s,
                                     .details = {{u"session-id"_s, qEnvironmentVariable("XDG_SESSION_ID")}}};
    call << QVariant::fromValue(session) << QString(QLocale::system().name() + ".UTF-8"_L1) << QString(agentPath);
    whenAnswered(m_bus.asyncCall(call), this, [](const QDBusPendingCall &answer) {
        if (answer.isError()) {
            // Another agent answers for this session, for example. It is not pushed aside.
            qCWarning(lcPermissions) << "Orla does not ask for permissions here:" << answer.error().name();
        }
    });
}

bool Permissions::isFromPolkit(const QDBusMessage &call) const
{
    return !m_owner.isEmpty() && call.service() == m_owner;
}

QString Permissions::message() const
{
    return m_requests.isEmpty() ? QString() : plainNoticeLine(m_requests.constFirst().message, longestMessage);
}

QString Permissions::program() const
{
    if (m_requests.isEmpty()) {
        return {};
    }
    const Process process = processOf(m_requests.constFirst().details.value(u"polkit.subject-pid"_s).toLongLong());
    const QString known = m_recognize ? m_recognize(process).name : QString();
    return plainNoticeLine(known.isEmpty() ? process.program : known, longestPrompt);
}

QString Permissions::command() const
{
    return m_requests.isEmpty()
               ? QString()
               : plainNoticeLine(m_requests.constFirst().details.value(u"command_line"_s), longestCommand);
}

QString Permissions::account() const
{
    return m_requests.isEmpty() ? QString() : nameOfAccount(m_requests.constFirst().accounts.constFirst());
}

QString Permissions::otherAccount() const
{
    return m_requests.isEmpty() || m_requests.constFirst().accounts.size() < 2
               ? QString()
               : nameOfAccount(m_requests.constFirst().accounts.at(1));
}

void Permissions::receive(const Request &request)
{
    if (!isFromPolkit(request.call)) {
        m_bus.send(request.call.createErrorReply(QDBusError::AccessDenied, u"Only polkit may ask"_s));
        return;
    }
    if (request.accounts.isEmpty() || m_requests.size() >= mostWaiting) {
        m_bus.send(request.call.createErrorReply(refused, u"Orla cannot ask this"_s));
        return;
    }
    m_requests.append(request);
    if (m_requests.size() == 1) {
        m_tries = 0;
        converse();
    }
}

void Permissions::withdraw(const QString &cookie, const QDBusMessage &call)
{
    if (!isFromPolkit(call)) {
        m_bus.send(call.createErrorReply(QDBusError::AccessDenied, u"Only polkit may ask"_s));
        return;
    }
    m_bus.send(call.createReply());
    const auto found = std::ranges::find(m_requests, cookie, &Request::cookie);
    if (found == m_requests.end()) {
        return;
    }
    const QDBusMessage answer = found->call.createErrorReply(cancelled, u"It was withdrawn"_s);
    if (found == m_requests.begin()) {
        finish(answer);
    } else {
        m_requests.erase(found);
        m_bus.send(answer);
    }
}

// PAM asks what it wants, and nothing is on the screen before that.
void Permissions::converse()
{
    const Request &request = m_requests.constFirst();
    m_asked = false;
    m_conversation = new PolkitQt1::Agent::Session(accountIdentity(static_cast<uid_t>(request.accounts.constFirst())),
                                                   request.cookie, nullptr, this);
    connect(m_conversation, &PolkitQt1::Agent::Session::request, this, [this](const QString &prompt, bool echo) {
        m_prompt = asksForPassword(prompt) ? QString() : withoutColon(plainNoticeLine(prompt, longestPrompt));
        m_secret = !echo;
        m_asking = m_asked = m_writing = true;
        m_checking = false;
        Q_EMIT changed();
        Q_EMIT asked();
    });
    const auto tell = [this](const QString &text) {
        m_news = plainNoticeLine(text, longestMessage);
        const bool isFirst = !std::exchange(m_asking, true);
        Q_EMIT changed();
        if (isFirst) {
            Q_EMIT asked();
        }
    };
    connect(m_conversation, &PolkitQt1::Agent::Session::showInfo, this, tell);
    connect(m_conversation, &PolkitQt1::Agent::Session::showError, this, tell);
    connect(m_conversation, &PolkitQt1::Agent::Session::completed, this, &Permissions::ended);
    m_conversation->initiate();
}

void Permissions::ended(bool allowed)
{
    // It is over by itself, and there is nothing to cancel.
    m_conversation->disconnect(this);
    m_conversation->deleteLater();
    m_conversation.clear();
    const QDBusMessage call = m_requests.constFirst().call;
    if (allowed) {
        finish(call.createReply());
        return;
    }
    // Without a question there was no wrong answer: the system could not even ask.
    if (!m_asked || ++m_tries >= mostTries) {
        finish(call.createReply()); // polkit knows by itself that nobody proved anything.
        Q_EMIT denied();
        return;
    }
    m_wrong = true;
    converse();
}

void Permissions::leaveConversation()
{
    if (m_conversation) {
        m_conversation->disconnect(this);
        m_conversation->cancel();
        m_conversation->deleteLater();
        m_conversation.clear();
    }
    m_prompt.clear();
    m_news.clear();
    m_asking = m_asked = m_writing = m_wrong = m_checking = false;
    m_secret = true;
}

void Permissions::finish(const QDBusMessage &answer)
{
    leaveConversation();
    m_requests.removeFirst();
    m_bus.send(answer);
    Q_EMIT changed();
    if (!m_requests.isEmpty()) {
        m_tries = 0;
        converse();
    }
}

void Permissions::answer(const QString &text)
{
    if (!m_asking || m_checking || !m_conversation) {
        return;
    }
    m_checking = true;
    m_wrong = false;
    m_news.clear();
    Q_EMIT changed();
    m_conversation->setResponse(text);
}

void Permissions::refuse()
{
    if (m_asking && !m_requests.isEmpty()) {
        finish(m_requests.constFirst().call.createErrorReply(cancelled, u"The person refused it"_s));
    }
}

void Permissions::useOtherAccount()
{
    if (otherAccount().isEmpty()) {
        return;
    }
    leaveConversation();
    QList<uint> &accounts = m_requests.first().accounts;
    accounts.append(accounts.takeFirst());
    converse();
}

PermissionAgentAdaptor::PermissionAgentAdaptor(Permissions *permissions)
    : QDBusAbstractAdaptor(permissions), m_permissions(permissions)
{
}

void PermissionAgentAdaptor::BeginAuthentication(const QString & /*action*/, const QString &message,
                                                 const QString & /*icon*/, const PermissionDetails &details,
                                                 const QString &cookie, const QList<PermissionIdentity> &identities,
                                                 const QDBusMessage &call)
{
    call.setDelayedReply(true);
    QList<uint> accounts;
    for (const PermissionIdentity &identity : identities) {
        bool valid = false;
        const uint number = identity.details.value(u"uid"_s).toUInt(&valid);
        if (identity.kind == "unix-user"_L1 && valid && !accounts.contains(number)) {
            accounts.append(number);
        }
    }
    // The own one first, and the one of the system last.
    std::ranges::stable_sort(accounts, {}, [](uint number) { return number == getuid() ? 0 : number == 0 ? 2 : 1; });
    m_permissions->receive(
        {.cookie = cookie, .message = message, .details = details, .accounts = accounts, .call = call});
}

void PermissionAgentAdaptor::CancelAuthentication(const QString &cookie, const QDBusMessage &call)
{
    call.setDelayedReply(true);
    m_permissions->withdraw(cookie, call);
}
} // namespace Orla
