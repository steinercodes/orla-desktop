#pragma once

#include "shortcut_list.h"
#include "stored_values.h"

#include <QObject>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include <functional>

class QJSEngine;
class QQmlEngine;

namespace Orla
{
// What a person chose for Orla, in a file of their own that this or another computer can read again: how everything
// looks and works, and the keys. Not what only belongs to this computer or to the account: names, pictures, discs,
// networks, permissions, and what happened. A file from outside is as good as any value written by hand: each one is
// checked, and nothing of it is ever run.
class PreferenceCopy : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

public:
    static constexpr qint64 longest = 1024 * 1024;

    // One group of orlarc that a copy has.
    struct Group {
        QString name;
        // Everything that it understands of a group, with the default in the place of the rest.
        std::function<Entries(const KConfigGroup &)> read;
        QStringList without{}; // Not for a copy.
        QStringList kept{};    // Not lost when the original preferences come back.
    };

    // "shortcuts" can be null, and has to live longer than this.
    PreferenceCopy(KSharedConfig::Ptr config, ShortcutList *shortcuts, QObject *parent = nullptr);
    static PreferenceCopy *create(QQmlEngine *engine, QJSEngine *);
    [[nodiscard]] static const QList<Group> &groups();

    // A new file of this folder, which only the person can read. Another one with this name stays.
    Q_INVOKABLE void save(const QUrl &folder, const QString &name);
    // Whether it is one of these, before the person decides. Then bring() uses it.
    Q_INVOKABLE bool look(const QUrl &file);
    Q_INVOKABLE void bring();
    // As in the first session, except for the styles that the person made.
    Q_INVOKABLE void restore();

    [[nodiscard]] QByteArray text() const;

Q_SIGNALS:
    void saved(const QUrl &file);
    // "ignored" is how many values this version of Orla did not understand or accept.
    void brought(int ignored);
    void restored();
    void failed(const QString &reason);

private:
    [[nodiscard]] bool store();

    KSharedConfig::Ptr m_config;
    ShortcutList *m_shortcuts;
    // Of the file that the person looked at last.
    QHash<QString, Entries> m_found;
    std::optional<QVariantMap> m_keys;
    int m_ignored = 0;
};
} // namespace Orla
