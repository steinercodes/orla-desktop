#pragma once

#include <QDBusConnection>
#include <QObject>
#include <QString>
#include <QStringList>

// Stands in the place of the shell, in the private bus of this test.
class OtherShell : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.orla.Shell")

public:
    QStringList asked;
    QString state = QStringLiteral("{}");

    OtherShell()
    {
        QDBusConnection::sessionBus().registerObject(QStringLiteral("/org/orla/Shell"), this,
                                                     QDBusConnection::ExportAllSlots |
                                                         QDBusConnection::ExportAllSignals);
        QDBusConnection::sessionBus().registerService(QStringLiteral("org.orla.Shell"));
    }
    ~OtherShell() override
    {
        QDBusConnection::sessionBus().unregisterService(QStringLiteral("org.orla.Shell"));
        QDBusConnection::sessionBus().unregisterObject(QStringLiteral("/org/orla/Shell"));
    }
    Q_DISABLE_COPY_MOVE(OtherShell)

public slots:
    QString State()
    {
        return state;
    }
    void AddDesktop()
    {
        asked.append(QStringLiteral("add"));
    }
    void RenameDesktop(const QString &id, const QString &name)
    {
        asked.append(QStringLiteral("rename ") + id + QLatin1Char(' ') + name);
    }
    void MoveDesktop(const QString &id, int step)
    {
        asked.append(QStringLiteral("move ") + id + QLatin1Char(' ') + QString::number(step));
    }
    void RemoveDesktop(const QString &id)
    {
        asked.append(QStringLiteral("remove ") + id);
    }
    void ArrangeWindows(const QString &kind)
    {
        asked.append(QStringLiteral("arrange ") + kind);
    }
    void Leave()
    {
        asked.append(QStringLiteral("leave"));
    }

Q_SIGNALS:
    void StateChanged();
};

// And of what it does with the notices that it keeps: only how many there are.
class OtherNotices : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.orla.Shell.Notices")

public:
    explicit OtherNotices(int count) : m_count(count)
    {
        QDBusConnection::sessionBus().registerObject(QStringLiteral("/org/orla/Shell/Notices"), this,
                                                     QDBusConnection::ExportAllSlots |
                                                         QDBusConnection::ExportAllSignals);
        QDBusConnection::sessionBus().registerService(QStringLiteral("org.orla.Shell.Notices"));
    }
    ~OtherNotices() override
    {
        QDBusConnection::sessionBus().unregisterService(QStringLiteral("org.orla.Shell.Notices"));
        QDBusConnection::sessionBus().unregisterObject(QStringLiteral("/org/orla/Shell/Notices"));
    }
    Q_DISABLE_COPY_MOVE(OtherNotices)

public slots:
    [[nodiscard]] QString List() const
    {
        QStringList notices;
        for (int i = 0; i < m_count; ++i) {
            notices.append(
                QStringLiteral(R"({"id": "%1", "title": "Aviso", "at": "2026-12-22T12:00:00.000Z"})").arg(i));
        }
        return QStringLiteral(R"({"serving": true, "notices": [%1]})").arg(notices.join(QLatin1Char(',')));
    }
    void Clear()
    {
        m_count = 0;
        Q_EMIT Changed();
    }

Q_SIGNALS:
    void Changed();

private:
    int m_count;
};
