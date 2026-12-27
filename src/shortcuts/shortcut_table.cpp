#include "shortcut_table.h"

#include <QCoreApplication>
#include <QHash>
#include <QSet>

#include <algorithm>
#include <bit>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
const QString shell = u"orla-shell"_s;

QList<QKeySequence> sequences(std::initializer_list<QKeyCombination> keys)
{
    return {keys.begin(), keys.end()};
}

QList<QKeySequence> withModifiers(const QList<Qt::Key> &keys, Qt::KeyboardModifiers modifiers)
{
    QList<QKeySequence> result;
    std::ranges::transform(keys, std::back_inserter(result), [modifiers](Qt::Key key) { return modifiers | key; });
    return result;
}

QList<Shortcut> digitShortcuts(const DigitRow &digits)
{
    QList<Shortcut> result;
    for (std::size_t i = 0; i < digits.size(); ++i) {
        // The compositor has already used Shift to find these keys.
        QList<QKeySequence> plain = withModifiers(digits[i].plain, Qt::MetaModifier);
        if (i < 4) {
            plain.append(Qt::META | Qt::Key(Qt::Key_F1 + int(i))); // From KWin, which also has them with Ctrl alone.
        }
        result.append({{}, {u"kwin"_s, u"Switch to Desktop %1"_s.arg(i + 1)}, plain});
        result.append(
            {{}, {u"kwin"_s, u"OrlaCarry%1"_s.arg(i + 1)}, withModifiers(digits[i].shifted, Qt::MetaModifier)});
    }
    return result;
}
} // namespace

QList<Shortcut> shortcutTable(const DigitRow &digits)
{
    using enum Qt::Key;
    constexpr Qt::KeyboardModifier meta = Qt::MetaModifier;
    constexpr Qt::KeyboardModifiers metaShift = Qt::MetaModifier | Qt::ShiftModifier;
    constexpr Qt::KeyboardModifiers metaCtrl = Qt::MetaModifier | Qt::ControlModifier;
    const auto ofCompositor = [](const char *name) {
        return ShortcutAction{.component = u"kwin"_s, .name = QString::fromLatin1(name)};
    };
    QList<Shortcut> table{
        {u"launch"_s, {shell, u"launch"_s}, sequences({meta | Key_K, QKeyCombination(Key_Meta)})},
        {u"terminal"_s, {shell, u"terminal"_s}, sequences({meta | Key_T})},
        {u"deskNew"_s, {shell, u"deskNew"_s}, sequences({metaShift | Key_N})},
        {.id = u"settings"_s, .action = {shell, u"settings"_s}, .keys = sequences({meta | Key_Comma}), .since = 2},
        {.id = u"overview"_s, .action = {shell, u"overview"_s}, .keys = sequences({meta | Key_Q}), .since = 3},
        {.id = u"files"_s, .action = {shell, u"files"_s}, .keys = sequences({meta | Key_E}), .since = 7},
        // The compositor has already used Shift to find the key of a sign, so the ones with Shift have both signs.
        {.id = u"volUp"_s,
         .action = {shell, u"volUp"_s},
         .keys = sequences({meta | Key_Equal, QKeyCombination(Key_VolumeUp)}),
         .since = 4},
        {.id = u"volDown"_s,
         .action = {shell, u"volDown"_s},
         .keys = sequences({meta | Key_Minus, QKeyCombination(Key_VolumeDown)}),
         .since = 4},
        {.id = u"mute"_s,
         .action = {shell, u"mute"_s},
         .keys = sequences({meta | Key_0, QKeyCombination(Key_VolumeMute)}),
         .since = 4},
        {.id = u"mic"_s,
         .action = {shell, u"mic"_s},
         .keys = sequences({metaShift | Key_M, QKeyCombination(Key_MicMute)}),
         .since = 4},
        {.id = u"lightUp"_s,
         .action = {shell, u"lightUp"_s},
         .keys = sequences({metaShift | Key_Equal, meta | Key_Plus, QKeyCombination(Key_MonBrightnessUp)}),
         .since = 4},
        {.id = u"lightDown"_s,
         .action = {shell, u"lightDown"_s},
         .keys = sequences({metaShift | Key_Minus, meta | Key_Underscore, QKeyCombination(Key_MonBrightnessDown)}),
         .since = 4},
        // Of whatever plays. A key that only pauses never begins to play.
        {.id = u"play"_s,
         .action = {shell, u"play"_s},
         .keys = sequences({QKeyCombination(Key_MediaPlay), QKeyCombination(Key_MediaTogglePlayPause)}),
         .since = 8},
        {.id = u"pause"_s,
         .action = {shell, u"pause"_s},
         .keys = sequences({QKeyCombination(Key_MediaPause)}),
         .since = 8},
        {.id = u"stop"_s,
         .action = {shell, u"stop"_s},
         .keys = sequences({QKeyCombination(Key_MediaStop)}),
         .since = 8},
        {.id = u"next"_s,
         .action = {shell, u"next"_s},
         .keys = sequences({QKeyCombination(Key_MediaNext)}),
         .since = 8},
        {.id = u"previous"_s,
         .action = {shell, u"previous"_s},
         .keys = sequences({QKeyCombination(Key_MediaPrevious)}),
         .since = 8},
        {.id = u"cal"_s, .action = {shell, u"cal"_s}, .keys = sequences({meta | Key_N}), .since = 5},
        // Of the lock of the compositor, which has it also when the shell does not answer.
        {.id = u"lock"_s,
         .action = {u"ksmserver"_s, u"Lock Session"_s},
         .keys = sequences({meta | Key_L, QKeyCombination(Key_ScreenSaver)}),
         .visits = true},
        {.id = u"power"_s,
         .action = {shell, u"power"_s},
         .keys = sequences({QKeyCombination(Key_PowerOff)}),
         .since = 6},
        // Built into KWin.
        {u"cycle"_s, ofCompositor("Walk Through Windows"),
         sequences({meta | Key_W, Qt::ALT | Key_Tab, meta | Key_Tab})},
        {{},
         ofCompositor("Walk Through Windows (Reverse)"),
         sequences({metaShift | Key_W, Qt::ALT | Qt::SHIFT | Key_Tab, metaShift | Key_Tab})},
        {u"close"_s, ofCompositor("Window Close"), sequences({meta | Key_X, Qt::ALT | Key_F4})},
        {u"min"_s, ofCompositor("Window Minimize"), sequences({meta | Key_M})},
        {u"showDesk"_s, ofCompositor("Show Desktop"), sequences({meta | Key_D})},
        {u"deskNext"_s, ofCompositor("Switch to Next Desktop"), sequences({meta | Key_PageDown})},
        {u"deskPrev"_s, ofCompositor("Switch to Previous Desktop"), sequences({meta | Key_PageUp})},
        // The keys of the zoom are the ones of the volume in the design.
        {{}, ofCompositor("view_zoom_in"), sequences({metaCtrl | Key_Equal, metaCtrl | Key_Plus})},
        {{}, ofCompositor("view_zoom_out"), sequences({metaCtrl | Key_Minus})},
        {{}, ofCompositor("view_actual_size"), sequences({metaCtrl | Key_0})},
        // KWin also gives these a key with Ctrl alone, which belongs to the applications.
        {{}, ofCompositor("Expose"), sequences({meta | Key_F9})},
        {{}, ofCompositor("ExposeAll"), sequences({meta | Key_F10})},
        {{}, ofCompositor("ExposeClass"), sequences({meta | Key_F7})},
        // In kwin/scripts/orla-windows.
        {u"up"_s, ofCompositor("OrlaUp"), sequences({meta | Key_Up})},
        {u"down"_s, ofCompositor("OrlaDown"), sequences({meta | Key_Down})},
        {u"snapL"_s, ofCompositor("OrlaLeft"), sequences({meta | Key_Left})},
        {u"snapR"_s, ofCompositor("OrlaRight"), sequences({meta | Key_Right})},
        {u"tile"_s, ofCompositor("OrlaGrid"), sequences({meta | Key_G})},
        {u"sendNext"_s, ofCompositor("OrlaCarryNext"), sequences({metaShift | Key_PageDown})},
        {u"sendPrev"_s, ofCompositor("OrlaCarryPrevious"), sequences({metaShift | Key_PageUp})},
    };
    // On some keyboards, such as the ones of France, a digit without Shift is one of the signs that are used here. The
    // desktops are nine that belong together, and the others have another key.
    const QList<Shortcut> desktops = digitShortcuts(digits);
    QSet<QKeySequence> taken;
    for (const Shortcut &shortcut : desktops) {
        taken.unite({shortcut.keys.cbegin(), shortcut.keys.cend()});
    }
    for (Shortcut &shortcut : table) {
        shortcut.keys.removeIf([&taken](const QKeySequence &key) { return taken.contains(key); });
    }
    return table + desktops;
}

QStringList keyNames(const QKeySequence &sequence)
{
    if (sequence.isEmpty()) {
        return {};
    }
    const QHash<int, QString> names{
        {Qt::Key_Up, u"↑"_s},        {Qt::Key_Down, u"↓"_s},
        {Qt::Key_Left, u"←"_s},      {Qt::Key_Right, u"→"_s},
        {Qt::Key_PageUp, u"PgUp"_s}, {Qt::Key_PageDown, u"PgDn"_s},
        {Qt::Key_Equal, u"+"_s},     {Qt::Key_Space, QCoreApplication::translate("Orla::Shortcuts", "Space")},
    };
    const QKeyCombination key = sequence[0];
    QStringList parts;
    for (const auto &[modifier, name] : {std::pair{Qt::MetaModifier, "Meta"_L1},
                                         {Qt::ControlModifier, "Ctrl"_L1},
                                         {Qt::AltModifier, "Alt"_L1},
                                         {Qt::ShiftModifier, "Shift"_L1}}) {
        if (key.keyboardModifiers().testFlag(modifier)) {
            parts.append(name);
        }
    }
    parts.append(names.value(key.key(), QKeySequence(key.key()).toString(QKeySequence::PortableText)));
    return parts;
}

QKeySequence shownKey(const Shortcut &shortcut, QList<QKeySequence> keys)
{
    std::ranges::sort(keys);
    return keys.contains(shortcut.keys.value(0)) ? shortcut.keys.constFirst() : keys.value(0);
}

bool haveSameKeys(QList<QKeySequence> one, QList<QKeySequence> other)
{
    std::ranges::sort(one);
    std::ranges::sort(other);
    return one == other;
}

bool isForSession(const QKeySequence &sequence)
{
    if (sequence.isEmpty()) {
        return false;
    }
    const Qt::Key key = sequence[0].key();
    const Qt::KeyboardModifiers modifiers = sequence[0].keyboardModifiers() & ~Qt::KeypadModifier;
    return modifiers.testAnyFlags(Qt::MetaModifier | Qt::AltModifier) || std::popcount(modifiers.toInt()) >= 2 ||
           (key >= Qt::Key_F1 && key <= Qt::Key_F35);
}
} // namespace Orla
