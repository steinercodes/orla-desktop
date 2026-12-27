#pragma once

#include <QDBusConnection>
#include <QDBusObjectPath>
#include <QObject>
#include <QTimer>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
class Account
{
    Q_GADGET
    QML_VALUE_TYPE(account)
    Q_PROPERTY(uint id MEMBER id)
    Q_PROPERTY(QString login MEMBER login)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString picture MEMBER picture)
    Q_PROPERTY(int entrance MEMBER entrance) // Accounts::Entrance.
    Q_PROPERTY(bool administrator MEMBER administrator)

public:
    uint id = 0;
    QString login{};
    QString name{};    // The full one, or the one to log in.
    QString picture{}; // The url of a file that this program can read, or empty.
    int entrance = 0;
    bool administrator = false;

    bool operator==(const Account &) const = default;
};

// The people who use this computer, through AccountsService. The system decides who may change them, and asks for a
// password when it has to.
class Accounts : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    // Of the person who runs this program. Known also without the service.
    Q_PROPERTY(Orla::Account own READ own NOTIFY changed)
    Q_PROPERTY(QList<Orla::Account> others READ others NOTIFY changed)
    // An order is on its way.
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
    // Where a picture waits until the service has its own copy.
    Q_PROPERTY(QString pictureFile READ pictureFile CONSTANT)

public:
    // What it takes to begin a session: a password, none, one that is chosen then, or nothing helps, because it has no
    // password yet or was closed by whoever manages the computer.
    enum Entrance : quint8 { WithPassword, WithoutPassword, ChoosesPassword, Closed };
    Q_ENUM(Entrance)
    enum Problem : quint8 { NotAllowed, Failed, CreatedWithoutPassword };
    Q_ENUM(Problem)

    static constexpr int longestName = 60;

    Accounts(const QDBusConnection &bus, bool allowed, QObject *parent = nullptr);
    static Accounts *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return m_available;
    }
    [[nodiscard]] Account own() const
    {
        return m_own;
    }
    [[nodiscard]] QList<Account> others() const
    {
        return m_others;
    }
    [[nodiscard]] bool isBusy() const
    {
        return m_orders > 0;
    }
    [[nodiscard]] static QString pictureFile();

    // A name as the system can store it, or empty.
    [[nodiscard]] static QString cleanName(const QString &name);
    // The one to log in for a new account, which no other has: "Maria Clara" is "maria".
    [[nodiscard]] Q_INVOKABLE static QString loginFor(const QString &name);

    Q_INVOKABLE void setOwnName(const QString &name);
    // With pictureFile(), after it was written.
    Q_INVOKABLE void setOwnPicture();
    Q_INVOKABLE void add(const QString &name, const QString &login, const QString &password);
    Q_INVOKABLE void setPassword(uint id, const QString &password);
    Q_INVOKABLE void remove(uint id, bool withFiles);

Q_SIGNALS:
    void changed();
    void busyChanged();
    void failed(Orla::Accounts::Problem problem);
    void added(const QString &name);

private Q_SLOTS:
    void lookLater();

private:
    using Answered = std::function<void(const QDBusMessage &)>;

    void look();
    void read(const QStringList &paths);
    void tell(const QMap<QString, Account> &found);
    void order(const QString &path, const QString &interface, const QString &method, const QVariantList &arguments,
               const Answered &answered, Problem problem = Failed);
    void giveUp(Problem problem);

    QDBusConnection m_bus;
    bool m_allowed;
    bool m_available = false;
    Account m_own;
    QList<Account> m_others;
    QMap<uint, QString> m_paths;
    QTimer m_later;
    int m_question = 0;
    int m_orders = 0;
};
} // namespace Orla
