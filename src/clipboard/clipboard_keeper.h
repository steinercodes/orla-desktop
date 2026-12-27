#pragma once

#include <QObject>
#include <QPointer>

#include <memory>

class KSystemClipboard;
class QMimeData;

namespace Orla
{
// Wayland leaves what was copied with the program that copied it, and it is lost when that program ends. This keeps a
// copy of the last one, in memory, and gives it back then. It never keeps what a program marks as a secret.
class ClipboardKeeper : public QObject
{
    Q_OBJECT

public:
    // Of one kind of content. What is bigger stays only with its program.
    static constexpr qsizetype mostBytes = qsizetype{64} * 1024 * 1024;

    explicit ClipboardKeeper(KSystemClipboard &clipboard, QObject *parent = nullptr);
    ~ClipboardKeeper() override;
    Q_DISABLE_COPY_MOVE(ClipboardKeeper)

private:
    void look();
    [[nodiscard]] static std::unique_ptr<QMimeData> copyOf(const QMimeData &data);

    KSystemClipboard &m_clipboard;
    std::unique_ptr<QMimeData> m_kept;
    // The clipboard owns it, until somebody copies something else.
    QPointer<const QMimeData> m_given;
};
} // namespace Orla
