#include "file_drag.h"

#include "file_clipboard.h"
#include "file_operations.h"
#include "places.h"

#include <QDrag>
#include <QGuiApplication>
#include <QMimeData>
#include <QPixmap>
#include <QPointer>
#include <QStorageInfo>

#include <algorithm>

namespace Orla
{
void FileDrag::start(QQuickItem *from, const QList<QUrl> &files, const QImage &picture, qreal scale,
                     const QPoint &offset)
{
    if (!from || files.isEmpty() || m_isActive) {
        return;
    }
    QImage scaled = picture;
    scaled.setDevicePixelRatio(scale);
    // The drag has its own event loop, and whoever called this may be gone at its end.
    QMetaObject::invokeMethod(
        this, [this, item = QPointer(from), files, scaled, offset] { run(item, files, scaled, offset); },
        Qt::QueuedConnection);
}

void FileDrag::run(QQuickItem *from, const QList<QUrl> &files, const QImage &picture, const QPoint &offset)
{
    // The person may have let them go meanwhile.
    if (!from || m_isActive || QGuiApplication::mouseButtons() == Qt::NoButton) {
        return;
    }
    // Qt deletes it at the end.
    auto *drag = new QDrag(from);
    drag->setMimeData(FileClipboard::dataFor(files, false).release());
    if (!picture.isNull()) {
        drag->setPixmap(QPixmap::fromImage(picture));
        drag->setHotSpot(-offset);
    }
    m_isActive = true;
    Q_EMIT activeChanged();
    const QPointer<FileDrag> self(this);
    drag->exec(Qt::CopyAction | Qt::MoveAction, Qt::MoveAction);
    if (self) {
        m_isActive = false;
        Q_EMIT activeChanged();
    }
}

Qt::DropAction FileDrag::choose(Qt::DropActions supported, Qt::KeyboardModifiers modifiers, bool isSameDisc)
{
    Qt::DropAction wanted = isSameDisc ? Qt::MoveAction : Qt::CopyAction;
    if (modifiers.testFlag(Qt::ControlModifier)) {
        wanted = Qt::CopyAction;
    } else if (modifiers.testFlag(Qt::ShiftModifier)) {
        wanted = Qt::MoveAction;
    }
    if (supported.testFlag(wanted)) {
        return wanted;
    }
    // One that only lets them be taken as a copy keeps its files.
    return supported.testFlag(Qt::CopyAction) ? Qt::CopyAction : Qt::IgnoreAction;
}

bool FileDrag::isSameDisc(const QUrl &file, const QUrl &folder)
{
    if (file != m_file || folder != m_folder) {
        m_file = file;
        m_folder = folder;
        m_isSameDisc = file.isLocalFile() && folder.isLocalFile() &&
                       QStorageInfo(file.toLocalFile()).device() == QStorageInfo(folder.toLocalFile()).device();
    }
    return m_isSameDisc;
}

Qt::DropAction FileDrag::actionFor(const QList<QUrl> &files, int supported, const QUrl &folder)
{
    if (files.isEmpty() || folder.isEmpty() || !FileOperations::canPut(files, folder)) {
        return Qt::IgnoreAction;
    }
    const auto actions = Qt::DropActions::fromInt(supported);
    // Nothing is copied to the trash or out of it.
    if (Places::isInTrash(folder) || std::ranges::any_of(files, &Places::isInTrash)) {
        const bool isForNothing = Places::isInTrash(folder) && std::ranges::all_of(files, &Places::isInTrash);
        return isForNothing || !actions.testFlag(Qt::MoveAction) ? Qt::IgnoreAction : Qt::MoveAction;
    }
    return choose(actions, QGuiApplication::queryKeyboardModifiers(), isSameDisc(files.constFirst(), folder));
}

bool FileDrag::changes(const QList<QUrl> &files, Qt::DropAction action, const QUrl &folder)
{
    return action == Qt::CopyAction ||
           (action == Qt::MoveAction && std::ranges::any_of(files, [&folder](const QUrl &file) {
                return !Places::parentOf(file).matches(folder, QUrl::StripTrailingSlash);
            }));
}
} // namespace Orla
