#include "clipboard_keeper.h"

#include <KSystemClipboard>
#include <QMimeData>

#include <algorithm>
#include <ranges>
#include <utility>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr auto secretMark = "x-kde-passwordManagerHint"_L1;
// The lock screen puts it in the place of what was copied, and takes it away when it ends. What was there comes back
// then.
constexpr auto lockMark = "x-kde-lockscreen"_L1;

// Text in every form, the names of files, and whether they were cut.
bool isWords(const QString &format)
{
    return format.startsWith("text/"_L1) || format.startsWith("application/x-kde-"_L1) ||
           format == "x-special/gnome-copied-files"_L1;
}

// A program offers the same picture in many formats, and would have to write each of them. One is enough.
QString bestPicture(const QStringList &formats)
{
    for (const auto preferred : {"image/png"_L1, "image/jpeg"_L1}) {
        if (formats.contains(preferred)) {
            return preferred;
        }
    }
    const auto any =
        std::ranges::find_if(formats, [](const QString &format) { return format.startsWith("image/"_L1); });
    return any == formats.end() ? QString() : *any;
}
} // namespace

ClipboardKeeper::ClipboardKeeper(KSystemClipboard &clipboard, QObject *parent) : QObject(parent), m_clipboard(clipboard)
{
    connect(&m_clipboard, &KSystemClipboard::changed, this, [this](QClipboard::Mode mode) {
        if (mode == QClipboard::Clipboard) {
            look();
        }
    });
    look();
}

ClipboardKeeper::~ClipboardKeeper() = default;

void ClipboardKeeper::look()
{
    const QMimeData *data = m_clipboard.mimeData(QClipboard::Clipboard);
    if (data && (data == m_given || data->hasFormat(lockMark))) {
        return;
    }
    if (data && !data->formats().isEmpty()) {
        m_kept = copyOf(*data);
        return;
    }
    if (m_kept) {
        auto given = copyOf(*m_kept);
        m_given = given.get();
        m_clipboard.setMimeData(given.release(), QClipboard::Clipboard);
    }
}

// Nothing, when there is a secret in it or nothing that can be kept.
std::unique_ptr<QMimeData> ClipboardKeeper::copyOf(const QMimeData &data)
{
    const QStringList formats = data.formats();
    if (formats.contains(secretMark)) {
        return nullptr;
    }
    auto copy = std::make_unique<QMimeData>();
    const auto take = [&](const QString &format) {
        const QByteArray content = data.data(format);
        if (!content.isEmpty() && content.size() <= mostBytes) {
            copy->setData(format, content);
        }
    };
    std::ranges::for_each(formats | std::views::filter(isWords), take);
    if (const QString picture = bestPicture(formats); !picture.isEmpty()) {
        take(picture);
    }
    return copy->formats().isEmpty() ? nullptr : std::move(copy);
}
} // namespace Orla
