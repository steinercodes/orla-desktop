#pragma once

#include <QImage>
#include <QList>
#include <QObject>
#include <QPoint>
#include <QQuickItem>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// Files that a person drags to another folder, window or program: O.startDrag of design/orla-core.js. As there, they
// move. To another disc they are copied, as everywhere, because what is taken out of the computer has to stay in it
// too. Control and Shift choose one of the two.
class FileDrag : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // One that began in this program.
    Q_PROPERTY(bool active READ isActive NOTIFY activeChanged)

public:
    using QObject::QObject;

    [[nodiscard]] bool isActive() const
    {
        return m_isActive;
    }
    // "picture" follows the pointer, this far from it.
    Q_INVOKABLE void start(QQuickItem *from, const QList<QUrl> &files, const QImage &picture, qreal scale,
                           const QPoint &offset);
    // What letting them go over this folder does: Qt::MoveAction, Qt::CopyAction, or nothing. "supported" are the
    // actions that the program where they come from allows.
    Q_INVOKABLE [[nodiscard]] Qt::DropAction actionFor(const QList<QUrl> &files, int supported, const QUrl &folder);
    // Whether something would be different.
    Q_INVOKABLE [[nodiscard]] static bool changes(const QList<QUrl> &files, Qt::DropAction action, const QUrl &folder);

    [[nodiscard]] static Qt::DropAction choose(Qt::DropActions supported, Qt::KeyboardModifiers modifiers,
                                               bool isSameDisc);

Q_SIGNALS:
    void activeChanged();

private:
    void run(QQuickItem *from, const QList<QUrl> &files, const QImage &picture, const QPoint &offset);
    [[nodiscard]] bool isSameDisc(const QUrl &file, const QUrl &folder);

    bool m_isActive = false;
    // The last answer, because this is asked with every movement.
    QUrl m_file;
    QUrl m_folder;
    bool m_isSameDisc = true;
};
} // namespace Orla
