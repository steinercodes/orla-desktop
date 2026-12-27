#pragma once

#include "file_list.h"

#include <KDirWatch>

class KCoreDirLister;
namespace KIO
{
class Job;
}

namespace Orla
{
// What is in a folder, or in the trash, and what changes there.
class FolderModel : public FileList
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QUrl folder READ folder WRITE setFolder NOTIFY folderChanged)
    // Why nothing can be shown: "missing", "denied", "file" for something that is no folder, "failed", or empty.
    Q_PROPERTY(QString problem READ problem NOTIFY problemChanged)
    // These are not in the list.
    Q_PROPERTY(QList<QUrl> without READ without WRITE setWithout NOTIFY withoutChanged)

public:
    explicit FolderModel(QObject *parent = nullptr);

    [[nodiscard]] QUrl folder() const
    {
        return m_folder;
    }
    void setFolder(const QUrl &folder);
    [[nodiscard]] QString problem() const
    {
        return m_problem;
    }
    [[nodiscard]] QList<QUrl> without() const
    {
        return m_without;
    }
    void setWithout(const QList<QUrl> &urls);
    Q_INVOKABLE void reload();

Q_SIGNALS:
    void folderChanged();
    void problemChanged();
    void withoutChanged();

private:
    void fail(const KIO::Job *job);
    void setProblem(const QString &problem);
    // Nobody tells that the folder itself went away.
    void lookForFolder();
    // What arrived while the folder is read is shown together, a few times.
    void showWaiting();

    KCoreDirLister *m_lister;
    KDirWatch m_trash;
    QUrl m_folder;
    QString m_problem;
    QList<QUrl> m_without;
    QList<FileEntry> m_waiting;
    QTimer m_pause;
    // Something of the folder went away, or all of it.
    QTimer m_change;
    // Where the folder that is shown is in its disc, and since when.
    std::pair<quint64, QDateTime> m_place;
    bool m_mayRepeat = false;
};
} // namespace Orla
