#pragma once

#include "shortcut_table.h"

#include <KSharedConfig>

#include <QHash>
#include <QQmlEngine>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>

namespace Orla
{
// The global shortcuts of the design. The compositor does some of them, its script others, and the shell the rest.
// It gives the keys only once to each profile, so that a person's own changes stay. Those of the digits depend on the
// layout of the keyboard, and follow it while they are still the ones that it gave.
class Shortcuts : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    Shortcuts(std::unique_ptr<ShortcutRegistry> registry, KSharedConfig::Ptr config, const DigitRow &digits,
              QObject *parent = nullptr);
    static Shortcuts *create(QQmlEngine *engine, QJSEngine *);

    // The key of this action now, as text, or nothing when it has none.
    Q_INVOKABLE [[nodiscard]] QString text(const QString &id) const;
    // To call when all of the actions are there. False when some key did not reach its action. Only that one is tried
    // again in the next session, because the person may have changed the others by then.
    Q_INVOKABLE bool assign();

Q_SIGNALS:
    // One of the actions of the shell. The token lets a new window take the keyboard.
    void pressed(const QString &id, const QString &activationToken);

private:
    void addAction(const QString &id, const QString &text);

    [[nodiscard]] QStringList give(const QList<Shortcut> &shortcuts);

    std::unique_ptr<ShortcutRegistry> m_registry;
    KSharedConfig::Ptr m_config;
    QList<Shortcut> m_table;
    mutable QHash<QString, QString> m_texts; // Those that were asked for, until they change.
};
} // namespace Orla
