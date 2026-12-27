#include "digit_keys.h"

#include <KWayland/Client/connection_thread.h>
#include <KWayland/Client/keyboard.h>
#include <KWayland/Client/registry.h>
#include <KWayland/Client/seat.h>

#include <QFile>

#include <xkbcommon/xkbcommon.h>

#include <memory>
#include <optional>

using namespace KWayland::Client;

namespace Orla
{
namespace
{
// The "1" of any keyboard, as evdev numbers it, in the numbers of a keymap.
constexpr xkb_keycode_t firstDigit = 2 + 8;

struct Unreference {
    void operator()(xkb_context *context) const
    {
        xkb_context_unref(context);
    }
    void operator()(xkb_keymap *keymap) const
    {
        xkb_keymap_unref(keymap);
    }
};

// Of the symbols that this row has. Qt has the same function for its own use only.
std::optional<Qt::Key> keyOf(xkb_keysym_t symbol)
{
    if (symbol >= XKB_KEY_dead_grave && symbol <= XKB_KEY_dead_ogonek) {
        return Qt::Key(Qt::Key_Dead_Grave + int(symbol - XKB_KEY_dead_grave)); // In the same order.
    }
    const uint character = xkb_keysym_to_utf32(symbol);
    return character == 0 ? std::nullopt : std::optional(Qt::Key(QChar::toUpper(character)));
}

DigitRow plainRow()
{
    DigitRow row;
    constexpr std::array shifted{Qt::Key_Exclam,    Qt::Key_At,       Qt::Key_NumberSign,
                                 Qt::Key_Dollar,    Qt::Key_Percent,  Qt::Key_AsciiCircum,
                                 Qt::Key_Ampersand, Qt::Key_Asterisk, Qt::Key_ParenLeft};
    for (std::size_t i = 0; i < row.size(); ++i) {
        row[i] = {.plain = {Qt::Key(Qt::Key_1 + int(i))}, .shifted = {shifted[i]}};
    }
    return row;
}
} // namespace

DigitRow digitRow(const QByteArray &keymap)
{
    const std::unique_ptr<xkb_context, Unreference> context(xkb_context_new(XKB_CONTEXT_NO_DEFAULT_INCLUDES));
    const std::unique_ptr<xkb_keymap, Unreference> map(
        context ? xkb_keymap_new_from_string(context.get(), keymap.constData(), XKB_KEYMAP_FORMAT_TEXT_V1,
                                             XKB_KEYMAP_COMPILE_NO_FLAGS)
                : nullptr);
    if (!map) {
        return plainRow();
    }
    DigitRow row;
    QList<Qt::Key> known;
    for (xkb_layout_index_t layout = 0; layout < xkb_keymap_num_layouts(map.get()); ++layout) {
        for (const xkb_level_index_t level : {0, 1}) {
            for (std::size_t i = 0; i < row.size(); ++i) {
                const xkb_keysym_t *symbols = nullptr;
                const int count =
                    xkb_keymap_key_get_syms_by_level(map.get(), firstDigit + xkb_keycode_t(i), layout, level, &symbols);
                const std::optional<Qt::Key> key = count == 1 ? keyOf(symbols[0]) : std::nullopt;
                if (key && !known.contains(*key)) {
                    known.append(*key);
                    (level == 0 ? row[i].plain : row[i].shifted).append(*key);
                }
            }
        }
    }
    return known.isEmpty() ? plainRow() : row;
}

DigitRow currentDigitRow()
{
    const std::unique_ptr<ConnectionThread> connection(ConnectionThread::fromApplication());
    if (!connection) {
        return plainRow();
    }
    QByteArray keymap;
    Registry registry;
    std::unique_ptr<Seat> seat;
    std::unique_ptr<Keyboard> keyboard;
    QObject::connect(&registry, &Registry::seatAnnounced, &registry, [&](quint32 name, quint32 version) {
        seat.reset(registry.createSeat(name, version));
        QObject::connect(seat.get(), &Seat::hasKeyboardChanged, seat.get(), [&](bool present) {
            if (!present || keyboard) {
                return;
            }
            keyboard.reset(seat->createKeyboard());
            QObject::connect(keyboard.get(), &Keyboard::keymapChanged, keyboard.get(), [&keymap](int fd, quint32 size) {
                QFile file;
                if (file.open(fd, QIODevice::ReadOnly, QFileDevice::AutoCloseHandle)) {
                    if (const uchar *text = file.map(0, size, QFileDevice::MapPrivateOption)) {
                        // It ends with a zero, which is not part of it.
                        keymap = QByteArray(reinterpret_cast<const char *>(text),
                                            qsizetype(qstrnlen(reinterpret_cast<const char *>(text), size)));
                    }
                }
            });
        });
    });
    registry.create(connection.get());
    registry.setup();
    // The seat, then its keyboard, then the keymap.
    for (int step = 0; step < 3; ++step) {
        connection->roundtrip();
    }
    return digitRow(keymap);
}
} // namespace Orla
