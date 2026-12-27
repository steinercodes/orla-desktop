#pragma once

#include "agenda.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDate>
#include <QObject>
#include <QQmlEngine>
#include <QStringList>

using namespace Qt::StringLiterals;

// A program that sends notices, as any other of the session, and the day of today.
class NoticeSamples : public QObject
{
    Q_OBJECT

public:
    explicit NoticeSamples(QQmlEngine *engine) : QObject(engine), m_engine(engine) {}
    ~NoticeSamples() override
    {
        QDBusConnection::disconnectFromBus(name);
    }
    Q_DISABLE_COPY_MOVE(NoticeSamples)

    // Actions are an id and a name, one after the other.
    Q_INVOKABLE void send(const QString &sender, const QString &title, const QString &body,
                          const QStringList &actions = {}, bool urgent = false)
    {
        constexpr auto service = "org.freedesktop.Notifications"_L1;
        QDBusMessage call =
            QDBusMessage::createMethodCall(service, u"/org/freedesktop/Notifications"_s, service, u"Notify"_s);
        call.setArguments({sender, 0U, QString(), title, body, actions,
                           QVariantMap{{u"urgency"_s, QVariant::fromValue(uchar(urgent ? 2 : 1))}}, -1});
        m_bus.send(call);
    }
    Q_INVOKABLE void setToday(const QString &day)
    {
        m_engine->singletonInstance<Orla::Agenda *>("Orla.Calendar", "Agenda")
            ->setToday(QDate::fromString(day, Qt::ISODate));
    }

private:
    static constexpr auto name = "notice-samples"_L1;
    QQmlEngine *m_engine;
    QDBusConnection m_bus = QDBusConnection::connectToBus(QDBusConnection::SessionBus, name);
};
