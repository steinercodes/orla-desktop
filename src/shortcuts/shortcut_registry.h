#pragma once

#include <QKeySequence>
#include <QList>
#include <QObject>
#include <QStringList>

namespace Orla
{
// Something that a key does in the whole session, by the program that does it and its name there.
struct ShortcutAction {
    QString component;
    QString name;

    bool operator==(const ShortcutAction &) const = default;
};

struct ShortcutOwner {
    ShortcutAction action{};
    QString title{}; // For the person, as the program that has it wrote it.

    bool operator==(const ShortcutOwner &) const = default;
};

// Which keys do what in the whole session. The compositor keeps it.
class ShortcutRegistry : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    [[nodiscard]] virtual bool isAvailable() const = 0;
    // Whether the program that does it is there.
    [[nodiscard]] virtual bool has(const ShortcutAction &action) const = 0;
    [[nodiscard]] virtual QList<QKeySequence> keys(const ShortcutAction &action) const = 0;
    // Of many of them, in the same order: the compositor answers to each question only between two frames.
    [[nodiscard]] virtual QList<QList<QKeySequence>> keysOfAll(const QList<ShortcutAction> &actions) const
    {
        QList<QList<QKeySequence>> result;
        for (const ShortcutAction &action : actions) {
            result.append(keys(action));
        }
        return result;
    }
    // Any other action loses these keys.
    virtual void setKeys(const ShortcutAction &action, const QList<QKeySequence> &keys) = 0;
    // What this key does now. Without a name, nothing.
    [[nodiscard]] virtual ShortcutOwner owner(const QKeySequence &key) const = 0;

Q_SIGNALS:
    void changed(const Orla::ShortcutAction &action);
};
} // namespace Orla
