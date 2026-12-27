#pragma once

#include <QList>
#include <QObject>
#include <QUrl>
#include <QtQmlIntegration/qqmlintegration.h>

#include <memory>

class QMimeData;

namespace Orla
{
// Files on their way from one folder to another, in the forms that the programs of KDE and GNOME know too.
class FileClipboard : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Those that are there, from any program.
    Q_PROPERTY(QList<QUrl> files READ files NOTIFY changed)
    // They will leave where they are.
    Q_PROPERTY(bool cut READ isCut NOTIFY changed)

public:
    explicit FileClipboard(QObject *parent = nullptr);

    [[nodiscard]] QList<QUrl> files() const
    {
        return m_files;
    }
    [[nodiscard]] bool isCut() const
    {
        return m_isCut;
    }
    // This one was cut.
    Q_INVOKABLE [[nodiscard]] bool leaves(const QUrl &file) const
    {
        return m_isCut && m_files.contains(file);
    }
    Q_INVOKABLE void copy(const QList<QUrl> &files);
    Q_INVOKABLE void cutOut(const QList<QUrl> &files);
    // Of the form that GNOME knows, "copy" or "cut" and a file in each line. Nothing when one of them is not there.
    // Before the plain list, for which Qt 6.12.1 asks the portal of documents: when that is not there, or does not
    // answer in 10 ms, there is nothing left, and it can also have only some of them.
    Q_INVOKABLE [[nodiscard]] static QList<QUrl> filesIn(const QString &lines);
    // Files that were cut are only there once.
    Q_INVOKABLE void clear();

    [[nodiscard]] static std::unique_ptr<QMimeData> dataFor(const QList<QUrl> &files, bool cut);
    [[nodiscard]] static bool isCut(const QMimeData &data);

Q_SIGNALS:
    void changed();

private:
    void read();

    QList<QUrl> m_files;
    bool m_isCut = false;
};
} // namespace Orla
