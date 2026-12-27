#pragma once

#include <QByteArray>
#include <QList>

#include <array>

namespace Orla
{
// How the compositor names a digit of the main row when Meta is down. With Shift it takes the symbol of the layout,
// such as Meta+! for Meta+Shift+1, and in some layouts the digit itself needs Shift. There is one key for each layout,
// but for those that mean another digit in a layout before.
struct DigitKeys {
    QList<Qt::Key> plain{};
    QList<Qt::Key> shifted{};

    bool operator==(const DigitKeys &) const = default;
};

// From 1 to 9.
using DigitRow = std::array<DigitKeys, 9>;

// Of a keymap as compositors send it. A damaged one gives the row of the United States.
[[nodiscard]] DigitRow digitRow(const QByteArray &keymap);
// Of the keyboard in use. Waits for the compositor.
[[nodiscard]] DigitRow currentDigitRow();
} // namespace Orla
