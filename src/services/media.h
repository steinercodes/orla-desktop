#pragma once

#include <QDBusConnection>
#include <QDBusContext>
#include <QObject>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

#include <map>

class QDBusServiceWatcher;
class QJSEngine;
class QQmlEngine;

namespace Orla
{
// What is playing in any program that follows MPRIS. There is one place for it in the interface, so this is the player
// that began to play last, or the last one that stopped when none does.
class Media : public QObject, protected QDBusContext
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    Q_PROPERTY(bool playing READ isPlaying NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    // Who made it, or the name of the program when that is not known.
    Q_PROPERTY(QString by READ by NOTIFY changed)
    // The id of its desktop entry, when it tells it.
    Q_PROPERTY(QString application READ application NOTIFY changed)
    Q_PROPERTY(bool canPlay READ canPlay NOTIFY changed)
    Q_PROPERTY(bool canGoNext READ canGoNext NOTIFY changed)
    Q_PROPERTY(bool canGoPrevious READ canGoPrevious NOTIFY changed)
    Q_PROPERTY(bool canRaise READ canRaise NOTIFY changed)

public:
    explicit Media(const QDBusConnection &bus = QDBusConnection::sessionBus(), QObject *parent = nullptr);
    static Media *create(QQmlEngine *engine, QJSEngine *);

    [[nodiscard]] bool isAvailable() const
    {
        return current() != nullptr;
    }
    [[nodiscard]] bool isPlaying() const;
    [[nodiscard]] QString title() const;
    [[nodiscard]] QString by() const;
    [[nodiscard]] QString application() const;
    [[nodiscard]] bool canPlay() const;
    [[nodiscard]] bool canGoNext() const;
    [[nodiscard]] bool canGoPrevious() const;
    [[nodiscard]] bool canRaise() const;

    // Of the one that is shown, or of the last one that has something to play.
    Q_INVOKABLE void toggle();
    // All of them.
    Q_INVOKABLE void pause();
    Q_INVOKABLE void stop();
    Q_INVOKABLE void next();
    Q_INVOKABLE void previous();
    // The window of the program that plays.
    Q_INVOKABLE void raise();

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void propertiesChanged(const QString &interface, const QVariantMap &properties, const QStringList &invalidated);

private:
    struct Player {
        QString owner{}; // The connection, which signals come from.
        QVariantMap application{};
        QVariantMap player{};
        QString title{};
        QString by{};
        int turn = 0; // Larger for the one that played or stopped later.
    };

    void add(const QString &service, const QString &owner);
    void remove(const QString &service);
    void ask(const QString &service, const QString &interface);
    void take(const QString &service, const QString &interface, const QVariantMap &properties);
    // Of the one that is shown.
    void call(const QString &interface, const QString &method);
    void call(const QString &service, const QString &interface, const QString &method);
    void callPlaying(const QString &method);
    [[nodiscard]] const std::pair<const QString, Player> *current() const;
    [[nodiscard]] bool can(const QString &property) const;

    QDBusConnection m_bus;
    QDBusServiceWatcher *m_watcher;
    std::map<QString, Player> m_players;
    int m_turn = 0;
};
} // namespace Orla
