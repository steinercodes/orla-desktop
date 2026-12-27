#pragma once

#include "digit_keys.h"
#include "shortcut_registry.h"

#include <QKeySequence>
#include <QStringList>

namespace Orla
{
// An action that Orla gives keys to. "id" is its name in the prototype, or empty when it has none there.
struct Shortcut {
    QString id;
    ShortcutAction action;
    // The first one is the one that menus show.
    QList<QKeySequence> keys;
    int since = 1; // The version of the table that brought it.
    // Its program is not always there, and gives it these keys by itself.
    bool visits = false;
};

// Of the table. The ones that are newer than the last one of a profile get their keys once.
constexpr int shortcutsVersion = 8;

[[nodiscard]] QList<Shortcut> shortcutTable(const DigitRow &digits);

// The parts of a key as menus write them: "Meta" and "↑".
[[nodiscard]] QStringList keyNames(const QKeySequence &sequence);

// The one to show: the key of the table while the action has it, or else the first one. Empty when there are none. The
// registry gives them in any order.
[[nodiscard]] QKeySequence shownKey(const Shortcut &shortcut, QList<QKeySequence> keys);

[[nodiscard]] bool haveSameKeys(QList<QKeySequence> one, QList<QKeySequence> other);

// Whether a person can give this key to an action of the whole session: with Meta or Alt, with two others, or one of
// the F keys. Ctrl or Shift alone belong to the applications.
[[nodiscard]] bool isForSession(const QKeySequence &sequence);
} // namespace Orla
