#pragma once

#include "shortcut_registry.h"

#include <QHash>

// What KWin would keep, with some of the keys that it has by itself. Only the name of an action matters.
class FakeRegistry : public Orla::ShortcutRegistry
{
public:
    QHash<QString, QList<QKeySequence>> owned{
        {QStringLiteral("Edit Tiles"), {QKeySequence(QStringLiteral("Meta+T"))}},
        {QStringLiteral("Window Maximize"), {QKeySequence(QStringLiteral("Meta+PgUp"))}},
        {QStringLiteral("Window Close"), {QKeySequence(QStringLiteral("Alt+F4"))}}};
    // An action that does not exist takes no key.
    QString absent;
    // The programs that are not there.
    QStringList away;
    bool available = true;
    int changes = 0;

    [[nodiscard]] bool isAvailable() const override
    {
        return available;
    }
    [[nodiscard]] bool has(const Orla::ShortcutAction &action) const override
    {
        return available && !away.contains(action.component);
    }
    [[nodiscard]] QList<QKeySequence> keys(const Orla::ShortcutAction &action) const override
    {
        return owned.value(action.name);
    }
    void setKeys(const Orla::ShortcutAction &action, const QList<QKeySequence> &keys) override
    {
        ++changes;
        m_components[action.name] = action.component;
        for (QList<QKeySequence> &others : owned) {
            others.removeIf([&keys](const QKeySequence &key) { return keys.contains(key); });
        }
        if (action.name != absent) {
            owned[action.name] = QList<QKeySequence>(keys.rbegin(), keys.rend()); // In another order.
        }
        Q_EMIT changed(action);
    }
    [[nodiscard]] Orla::ShortcutOwner owner(const QKeySequence &key) const override
    {
        for (const auto &[name, keys] : owned.asKeyValueRange()) {
            if (keys.contains(key)) {
                return {.action = {.component = m_components.value(name, QStringLiteral("kwin")), .name = name},
                        .title = "Title of " + name};
            }
        }
        return {};
    }
    // What is left of its keys in its file.
    [[nodiscard]] QHash<QString, QList<QKeySequence>> stored() const
    {
        QHash<QString, QList<QKeySequence>> result;
        for (const auto &[name, keys] : owned.asKeyValueRange()) {
            const QByteArray text = QKeySequence::listToString(keys, QKeySequence::PortableText).toUtf8();
            result[name] = QKeySequence::listFromString(QString::fromUtf8(text), QKeySequence::PortableText);
        }
        return result;
    }

private:
    QHash<QString, QString> m_components;
};
