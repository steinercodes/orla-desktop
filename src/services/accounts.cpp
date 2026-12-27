#include "accounts.h"

#include "password_hash.h"
#include "pending_call.h"
#include "power_actions.h"

#include <KUser>

#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QDir>
#include <QFileInfo>
#include <QLoggingCategory>
#include <QQmlEngine>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QUrl>

#include <grp.h>
#include <unistd.h>

#include <chrono>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

Q_LOGGING_CATEGORY(lcAccounts, "orla.accounts")

namespace Orla
{
namespace
{
constexpr auto service = "org.freedesktop.Accounts"_L1;
constexpr auto path = "/org/freedesktop/Accounts"_L1;
constexpr auto managerInterface = "org.freedesktop.Accounts"_L1;
constexpr auto userInterface = "org.freedesktop.Accounts.User"_L1;
constexpr auto propertiesInterface = "org.freedesktop.DBus.Properties"_L1;
constexpr int patience = 10'000;     // Milliseconds.
constexpr int asking = 5 * 60'000;   // While somebody proves that they manage the computer.
constexpr qsizetype mostUsers = 100; // A list that a person can use.
constexpr int longestLogin = 24;

// The words of the service.
constexpr int commonAccount = 0;
constexpr int administrator = 1;
constexpr int passwordAtNextLogin = 1;
constexpr int noPassword = 2;

QDBusMessage message(const QString &object, const QString &interface, const QString &method)
{
    return QDBusMessage::createMethodCall(service, object, interface, method);
}

QString pictureAt(const QString &file)
{
    const QFileInfo info(file);
    return info.isFile() && info.isReadable() ? QUrl::fromLocalFile(info.absoluteFilePath()).toString() : QString();
}

Account accountFrom(const QVariantMap &values)
{
    Account account{.id = values.value(u"Uid"_s).toUInt(),
                    .login = values.value(u"UserName"_s).toString(),
                    .name = values.value(u"RealName"_s).toString().simplified(),
                    .picture = pictureAt(values.value(u"IconFile"_s).toString()),
                    .administrator = values.value(u"AccountType"_s).toInt() == administrator};
    if (account.name.isEmpty()) {
        account.name = account.login;
    }
    const int mode = values.value(u"PasswordMode"_s).toInt();
    account.entrance = values.value(u"Locked"_s).toBool() ? Accounts::Closed
                       : mode == noPassword               ? Accounts::WithoutPassword
                       : mode == passwordAtNextLogin      ? Accounts::ChoosesPassword
                                                          : Accounts::WithPassword;
    return account;
}

Account accountOfThisProgram()
{
    const KUser user;
    const QString name = user.property(KUser::FullName).toString().simplified();
    return {.id = getuid(), .login = user.loginName(), .name = name.isEmpty() ? user.loginName() : name};
}

bool isTaken(const QString &login)
{
    // A new account also gets a group with its name.
    return KUser(login).isValid() || KUserGroup(login).isValid();
}
} // namespace

Accounts::Accounts(const QDBusConnection &bus, bool allowed, QObject *parent)
    : QObject(parent), m_bus(bus), m_allowed(allowed), m_own(accountOfThisProgram())
{
    m_later.setSingleShot(true);
    m_later.setInterval(50ms); // One change is many messages.
    connect(&m_later, &QTimer::timeout, this, &Accounts::look);
    auto *watcher = new QDBusServiceWatcher(service, m_bus, QDBusServiceWatcher::WatchForOwnerChange, this);
    connect(watcher, &QDBusServiceWatcher::serviceOwnerChanged, this,
            [this](const QString &, const QString &, const QString &owner) {
                // It ends by itself when nobody asks anything, and what it told is still true.
                if (!owner.isEmpty()) {
                    lookLater();
                }
            });
    for (const auto signal : {"UserAdded"_L1, "UserDeleted"_L1}) {
        m_bus.connect(service, path, managerInterface, signal, this, SLOT(lookLater()));
    }
    m_bus.connect(service, QString(), userInterface, u"Changed"_s, this, SLOT(lookLater()));
    if (m_bus.isConnected()) {
        look();
    }
}

Accounts *Accounts::create(QQmlEngine *engine, QJSEngine *)
{
    return new Accounts(QDBusConnection::systemBus(), PowerActions::isAllowed(), engine);
}

QString Accounts::pictureFile()
{
    const QDir folder(QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation));
    return folder.filePath(u"orla-account.png"_s);
}

void Accounts::lookLater()
{
    m_later.start();
}

void Accounts::look()
{
    whenAnswered(m_bus.asyncCall(message(path, managerInterface, u"ListCachedUsers"_s), patience), this,
                 [this, question = ++m_question](const QDBusPendingCall &list) {
                     const QDBusPendingReply<QList<QDBusObjectPath>> reply = list;
                     if (question != m_question) {
                         return;
                     }
                     if (reply.isError()) {
                         if (std::exchange(m_available, false)) {
                             Q_EMIT changed();
                         }
                         return;
                     }
                     QStringList paths;
                     const QList<QDBusObjectPath> all = reply.value().first(qMin(mostUsers, reply.value().size()));
                     for (const QDBusObjectPath &one : all) {
                         paths.append(one.path());
                     }
                     // The list only has those who already entered.
                     QDBusMessage own = message(path, managerInterface, u"FindUserById"_s);
                     own << qint64{m_own.id};
                     whenAnswered(m_bus.asyncCall(own, patience), this,
                                  [this, question, paths](const QDBusPendingCall &answer) {
                                      const QDBusPendingReply<QDBusObjectPath> found = answer;
                                      if (question != m_question) {
                                          return;
                                      }
                                      const bool isNew = !found.isError() && !paths.contains(found.value().path());
                                      read(isNew ? paths + QStringList{found.value().path()} : paths);
                                  });
                 });
}

void Accounts::read(const QStringList &paths)
{
    struct Round {
        QMap<QString, Account> found;
        qsizetype waiting = 0;
    };
    const auto round = std::make_shared<Round>();
    round->waiting = paths.size();
    if (paths.isEmpty()) {
        tell({});
        return;
    }
    for (const QString &one : paths) {
        QDBusMessage question = message(one, propertiesInterface, u"GetAll"_s);
        question << QString(userInterface);
        whenAnswered(m_bus.asyncCall(question, patience), this,
                     [this, round, one, number = m_question](const QDBusPendingCall &answer) {
                         const QDBusPendingReply<QVariantMap> reply = answer;
                         if (number != m_question) {
                             return;
                         }
                         // One that was removed in the meantime does not answer.
                         if (!reply.isError() && !reply.value().value(u"SystemAccount"_s).toBool()) {
                             round->found.insert(one, accountFrom(reply.value()));
                         }
                         if (--round->waiting == 0) {
                             tell(round->found);
                         }
                     });
    }
}

void Accounts::tell(const QMap<QString, Account> &found)
{
    Account own = m_own;
    QList<Account> others;
    m_paths.clear();
    for (const auto &[object, account] : found.asKeyValueRange()) {
        m_paths.insert(account.id, object);
        if (account.id == m_own.id) {
            own = account;
        } else {
            others.append(account);
        }
    }
    std::ranges::sort(others, [](const Account &a, const Account &b) {
        const int order = a.name.localeAwareCompare(b.name);
        return order != 0 ? order < 0 : a.id < b.id;
    });
    if (!m_available || own != m_own || others != m_others) {
        m_available = true;
        m_own = std::move(own);
        m_others = std::move(others);
        Q_EMIT changed();
    }
}

QString Accounts::cleanName(const QString &name)
{
    // The system stores it in a line of fields.
    static const QRegularExpression separators(uR"([:,=\\"\p{C}]+)"_s);
    return QString(name).replace(separators, u" "_s).simplified().left(longestName).trimmed();
}

QString Accounts::loginFor(const QString &name)
{
    static const QRegularExpression others(u"[^a-z0-9 ]+"_s);
    static const QRegularExpression notALetter(u"^[^a-z]+"_s);
    // Without the accents, which are apart in this form.
    const QString plain =
        cleanName(name).normalized(QString::NormalizationForm_KD).toLower().remove(others).simplified();
    QStringList words = plain.split(u' ', Qt::SkipEmptyParts);
    // One letter alone, such as the one of an ordinal number, says nothing.
    while (words.size() > 1 && QString(words.constFirst()).remove(notALetter).size() < 2) {
        words.removeFirst();
    }
    QString first = words.value(0).remove(notALetter).left(longestLogin);
    if (first.isEmpty()) {
        first = u"user"_s;
    }
    const QString whole =
        first + words.sliced(qMin(qsizetype{1}, words.size())).join(QString()).left(longestLogin - first.size());
    for (const QString &candidate : {first, whole}) {
        if (!isTaken(candidate)) {
            return candidate;
        }
    }
    int number = 2;
    while (isTaken(first + QString::number(number))) {
        ++number;
    }
    return first + QString::number(number);
}

void Accounts::giveUp(Problem problem)
{
    Q_EMIT failed(problem);
    Q_EMIT changed(); // So that a field shows again what there is.
}

void Accounts::order(const QString &object, const QString &interface, const QString &method,
                     const QVariantList &arguments, const Answered &answered, Problem problem)
{
    if (!m_allowed || object.isEmpty()) {
        giveUp(problem);
        return;
    }
    QDBusMessage call = message(object, interface, method);
    call.setArguments(arguments);
    call.setInteractiveAuthorizationAllowed(true);
    ++m_orders;
    Q_EMIT busyChanged();
    // The watcher of the answer owns the function. NOLINTNEXTLINE(clang-analyzer-cplusplus.NewDeleteLeaks)
    whenAnswered(m_bus.asyncCall(call, asking), this, [=, this](const QDBusPendingCall &answer) {
        --m_orders;
        if (answer.isError()) {
            // Never the message: it can have what was typed.
            qCWarning(lcAccounts) << method << "was refused:" << answer.error().name();
            const bool denied = answer.error().name().endsWith(".PermissionDenied"_L1);
            giveUp(denied && problem == Failed ? NotAllowed : problem);
        } else {
            answered(answer.reply());
            lookLater();
        }
        Q_EMIT busyChanged();
    });
}

void Accounts::setOwnName(const QString &name)
{
    const QString clean = cleanName(name);
    if (clean.isEmpty() || clean == m_own.name) {
        Q_EMIT changed();
        return;
    }
    order(m_paths.value(m_own.id), userInterface, u"SetRealName"_s, {clean}, [](const QDBusMessage &) {});
}

void Accounts::setOwnPicture()
{
    order(m_paths.value(m_own.id), userInterface, u"SetIconFile"_s, {pictureFile()},
          [](const QDBusMessage &) { QFile::remove(pictureFile()); });
}

void Accounts::add(const QString &name, const QString &login, const QString &password)
{
    const QString clean = cleanName(name);
    // Before anything is created.
    const QString hash = hashOfPassword(password);
    if (clean.isEmpty() || login.isEmpty() || hash.isEmpty()) {
        giveUp(Failed);
        return;
    }
    order(path, managerInterface, u"CreateUser"_s, {login, clean, commonAccount},
          [this, clean, hash](const QDBusMessage &answer) {
              const QString object = answer.arguments().value(0).value<QDBusObjectPath>().path();
              // Nobody enters without a password: until this, the account is closed.
              order(
                  object, userInterface, u"SetPassword"_s, {hash, QString()},
                  [this, clean](const QDBusMessage &) { Q_EMIT added(clean); }, CreatedWithoutPassword);
          });
}

void Accounts::setPassword(uint id, const QString &password)
{
    const QString hash = hashOfPassword(password);
    if (hash.isEmpty()) {
        giveUp(Failed);
        return;
    }
    order(m_paths.value(id), userInterface, u"SetPassword"_s, {hash, QString()}, [](const QDBusMessage &) {});
}

void Accounts::remove(uint id, bool withFiles)
{
    if (id == m_own.id || !m_paths.contains(id)) {
        giveUp(Failed);
        return;
    }
    order(path, managerInterface, u"DeleteUser"_s, {qint64{id}, withFiles}, [](const QDBusMessage &) {});
}
} // namespace Orla
