#pragma once

#include "object_tree.h"

#include <QDBusAbstractAdaptor>
#include <QDBusMessage>
#include <QtQmlIntegration/qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// What BlueZ asks while a device is paired, whichever program began it. Only the interface of the session answers, and
// nothing is ever accepted without the person.
class PairingQuestions : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // "": nothing. "compare": the same code has to be in both. "show": the person writes the code in the device.
    // "write": the person writes here the code of the device. "allow": it only wants to enter.
    Q_PROPERTY(QString kind READ kind NOTIFY changed)
    Q_PROPERTY(QString device READ device NOTIFY changed)
    Q_PROPERTY(QString code READ code NOTIFY changed)
    // Only digits, for "write".
    Q_PROPERTY(bool numeric READ isNumeric NOTIFY changed)

public:
    explicit PairingQuestions(const QDBusConnection &bus = QDBusConnection::systemBus(), QObject *parent = nullptr);
    static PairingQuestions *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] QString kind() const
    {
        return m_question.kind;
    }
    [[nodiscard]] QString device() const;
    [[nodiscard]] QString code() const
    {
        return m_question.code;
    }
    [[nodiscard]] bool isNumeric() const
    {
        return m_question.numeric;
    }

    // The code is only for "write".
    Q_INVOKABLE void accept(const QString &code = QString());
    Q_INVOKABLE void refuse();

Q_SIGNALS:
    void changed();

private:
    friend class PairingAgentAdaptor;

    struct Question {
        QString kind{};
        QString path{};
        QString code{};
        bool numeric = false;
        QDBusMessage message{};
    };

    void enlist(const QString &owner);
    void ask(const Question &question);
    void cancel(const QDBusMessage &message);
    void finish(const QDBusMessage &answer);
    void treeChanged();

    QDBusConnection m_bus;
    ObjectTree m_tree;
    QString m_owner; // The only program that may ask.
    Question m_question;
};

// org.bluez.Agent1.
class PairingAgentAdaptor : public QDBusAbstractAdaptor
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.bluez.Agent1")

public:
    explicit PairingAgentAdaptor(PairingQuestions *questions);

public Q_SLOTS:
    void Release();
    QString RequestPinCode(const QDBusObjectPath &device, const QDBusMessage &message);
    void DisplayPinCode(const QDBusObjectPath &device, const QString &code, const QDBusMessage &message);
    uint RequestPasskey(const QDBusObjectPath &device, const QDBusMessage &message);
    void DisplayPasskey(const QDBusObjectPath &device, uint code, ushort entered, const QDBusMessage &message);
    void RequestConfirmation(const QDBusObjectPath &device, uint code, const QDBusMessage &message);
    void RequestAuthorization(const QDBusObjectPath &device, const QDBusMessage &message);
    void AuthorizeService(const QDBusObjectPath &device, const QString &uuid, const QDBusMessage &message);
    void Cancel(const QDBusMessage &message);

private:
    PairingQuestions *m_questions;
};
} // namespace Orla
