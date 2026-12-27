#pragma once

#include "disc.h"
#include "object_tree.h"

#include <QElapsedTimer>
#include <QHash>
#include <QSet>
#include <QTimer>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// The discs that the person puts in and takes out, as UDisks2 has them. None of them is opened by itself.
class Discs : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    Q_PROPERTY(QList<Orla::Disc> all READ all NOTIFY changed)
    // The one whose password is wanted, by open(). Empty without any.
    Q_PROPERTY(QString locked READ locked NOTIFY asked)
    Q_PROPERTY(QString lockedName READ lockedName NOTIFY asked)
    // The last password was not the one.
    Q_PROPERTY(bool wrong READ isWrong NOTIFY asked)
    // The service is at the password, which may take some seconds.
    Q_PROPERTY(bool checking READ isChecking NOTIFY asked)

public:
    explicit Discs(const QDBusConnection &bus = QDBusConnection::systemBus(), QObject *parent = nullptr);
    static Discs *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return m_tree.isAvailable();
    }
    [[nodiscard]] const QList<Disc> &all() const
    {
        return m_all;
    }
    [[nodiscard]] QString locked() const
    {
        return m_locked;
    }
    [[nodiscard]] QString lockedName() const;
    [[nodiscard]] bool isWrong() const
    {
        return m_wrong;
    }
    [[nodiscard]] bool isChecking() const
    {
        return m_checking;
    }
    // An empty value when there is none.
    Q_INVOKABLE [[nodiscard]] Orla::Disc disc(const QString &id) const;
    // How this disc is called: by its label, or by what is printed on it.
    [[nodiscard]] static QString nameOf(const QString &label, const QString &kind, qint64 size);

    // Leads to opened(), also when it already is. One with a password asks for it first.
    Q_INVOKABLE void open(const QString &id);
    Q_INVOKABLE void unlock(const QString &password);
    Q_INVOKABLE void giveUp();
    // All of the drive where it is, after everything is written.
    Q_INVOKABLE void eject(const QString &id);
    // How much of each open one is free.
    Q_INVOKABLE void measure();

Q_SIGNALS:
    void changed();
    void asked();
    // This session is the one that opened it.
    void opened(const QString &name, const QString &folder);
    // Together with opened(), when the system only accepts to read it: it was taken out too early, or Windows still has
    // it.
    void openedToRead(const QString &name);
    // A drive that was not there. These are its discs.
    void arrived(const QString &drive, const QList<Orla::Disc> &discs);
    void ejected(const QString &drive, const QString &name);
    // Without being ejected. "lost" when it was open, and something may not have been written.
    void left(const QString &drive, const QString &name, bool lost);
    // The reason is "busy", "refused", "unreadable" or "other". "programs" are those that use it.
    void failed(const QString &name, const QString &reason, const QString &programs);

private:
    void read();
    [[nodiscard]] QList<Disc> list();
    [[nodiscard]] Disc describe(const QString &block, const QString &drive) const;
    [[nodiscard]] QString kindOf(const QString &drive) const;
    [[nodiscard]] QString clearOf(const QString &block) const;
    [[nodiscard]] QString folderOf(const QString &filesystem) const;
    // Something between the last list and this one: discs that came, that closed and that left.
    void compare(const QList<Disc> &before);
    void greet();
    enum class Access : quint8 { Full, Read };
    void mount(const QString &id, Access access = Access::Full);
    void enter(const QString &id);
    void leave(const QString &drive, const QString &name);
    void takeOut(const QString &drive, const QString &name);
    void setStep(const QString &key, const QString &step);
    void fail(const QString &key, const QString &name, const QDBusError &error, const QString &folder = {});

    ObjectTree m_tree;
    QList<Disc> m_all;
    QHash<QString, QString> m_steps; // By disc, and by drive while it is ejected.
    QHash<QString, qint64> m_free;   // By folder.
    QHash<QString, qint64> m_since;  // When each drive appeared.
    QSet<QString> m_greeted;         // Drives that the person already knows about.
    QSet<QString> m_ejected;         // Drives that may leave.
    QSet<QString> m_torn;            // Drives that went away while they were open.
    QElapsedTimer m_time;
    QTimer m_settling;
    QString m_locked;
    bool m_wrong = false;
    bool m_checking = false;
    bool m_begun = false;
};
} // namespace Orla
