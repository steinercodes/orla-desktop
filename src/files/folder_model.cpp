#include "folder_model.h"

#include "places.h"

#include <KCoreDirLister>
#include <KIO/ListJob>

#include <QDateTime>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

#include <qplatformdefs.h>

#include <chrono>
#include <utility>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace Orla
{
namespace
{
constexpr auto partsOfReading = 150ms;
// For a program that deletes a folder and makes it again.
constexpr auto timeOfAnother = 200ms;

// Another folder with the same name is in another place of the disc, or was made later in the same one.
std::pair<quint64, QDateTime> placeOf(const QUrl &folder)
{
    QT_STATBUF place;
    const QString path = folder.toLocalFile();
    if (path.isEmpty() || QT_STAT(QFile::encodeName(path).constData(), &place) != 0) {
        return {};
    }
    return {place.st_ino, QFileInfo(path).birthTime()};
}
} // namespace

FolderModel::FolderModel(QObject *parent) : FileList(parent), m_lister(new KCoreDirLister(this))
{
    m_lister->setDelayedMimeTypes(true);
    m_lister->setShowHiddenFiles(true);
    m_lister->setAutoErrorHandlingEnabled(false);
    connect(m_lister, &KCoreDirLister::itemsAdded, this, [this](const QUrl &, const KFileItemList &items) {
        QList<FileEntry> entries;
        entries.reserve(items.size());
        for (const KFileItem &item : items) {
            // One that went away in the meantime has no name.
            if (FileEntry entry = fileEntry(item); !entry.name.isEmpty() && !m_without.contains(entry.url)) {
                entries.append(std::move(entry));
            }
        }
        m_waiting.append(entries);
        if (!isLoading()) {
            showWaiting();
        } else if (!m_pause.isActive()) {
            m_pause.start();
        }
    });
    connect(m_lister, &KCoreDirLister::itemsDeleted, this, [this](const KFileItemList &items) {
        remove(items.urlList());
        m_change.start();
    });
    connect(m_lister, &KCoreDirLister::refreshItems, this, [this](const QList<std::pair<KFileItem, KFileItem>> &items) {
        QList<QUrl> gone;
        QList<FileEntry> entries;
        for (const auto &[before, now] : items) {
            if (before.url() != now.url()) {
                gone.append(before.url());
                Q_EMIT renamed(before.url(), now.url());
            }
            // The folder itself is told here too.
            if (now.url().matches(m_folder, QUrl::StripTrailingSlash) || m_without.contains(now.url())) {
                continue;
            }
            if (FileEntry entry = fileEntry(now); !entry.name.isEmpty()) {
                entries.append(std::move(entry));
            }
        }
        const QList<QUrl> chosen = selected();
        remove(gone);
        put(entries);
        // Something with another name is still what was selected.
        for (const auto &[before, now] : items) {
            if (before.url() != now.url() && chosen.contains(before.url())) {
                await({now.url()});
            }
        }
    });
    connect(m_lister, &KCoreDirLister::clear, this, [this] {
        m_waiting.clear();
        clearEntries();
        m_change.start();
    });
    connect(m_lister, &KCoreDirLister::completed, this, [this] {
        showWaiting();
        setLoading(false);
        lookForFolder();
        m_place = placeOf(m_folder);
    });
    connect(m_lister, &KCoreDirLister::canceled, this, [this] {
        lookForFolder();
        // KIO gives up on a folder that took the place of one that was just deleted.
        if (m_problem.isEmpty() && std::exchange(m_mayRepeat, false)) {
            // It is still in the middle of that.
            QMetaObject::invokeMethod(
                this,
                [this, folder = m_folder] {
                    if (folder == m_folder && isLoading()) {
                        m_lister->openUrl(folder, KCoreDirLister::Reload);
                    }
                },
                Qt::QueuedConnection);
            return;
        }
        showWaiting();
        setLoading(false);
    });
    connect(m_lister, &KCoreDirLister::jobError, this, &FolderModel::fail);
    m_change.setSingleShot(true);
    m_change.setInterval(timeOfAnother);
    connect(&m_change, &QTimer::timeout, this, [this] {
        lookForFolder();
        // KIO still follows the one that was deleted.
        if (m_problem.isEmpty() && !isLoading() && placeOf(m_folder) != m_place) {
            reload();
        }
    });
    m_pause.setSingleShot(true);
    m_pause.setInterval(partsOfReading);
    connect(&m_pause, &QTimer::timeout, this, &FolderModel::showWaiting);
    // The programs of KDE tell the others what they put in the trash, and the rest of them do not.
    const QString trash = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + "/Trash/files"_L1;
    m_trash.addDir(trash);
    connect(&m_trash, &KDirWatch::dirty, this, [this] {
        if (Places::isInTrash(m_folder)) {
            m_lister->updateDirectory(m_folder);
        }
    });
}

void FolderModel::setFolder(const QUrl &folder)
{
    if (folder == m_folder) {
        return;
    }
    m_folder = folder;
    Q_EMIT folderChanged();
    reload();
}

void FolderModel::reload()
{
    setProblem({});
    m_waiting.clear();
    clearEntries();
    if (m_folder.isEmpty()) {
        m_lister->stop();
        setLoading(false);
        return;
    }
    setLoading(true);
    m_mayRepeat = true;
    m_lister->openUrl(m_folder, KCoreDirLister::Reload);
}

void FolderModel::showWaiting()
{
    m_pause.stop();
    put(std::exchange(m_waiting, {}));
}

void FolderModel::setWithout(const QList<QUrl> &urls)
{
    if (urls != m_without) {
        m_without = urls;
        remove(urls);
        Q_EMIT withoutChanged();
    }
}

void FolderModel::setProblem(const QString &problem)
{
    if (problem != m_problem) {
        m_problem = problem;
        Q_EMIT problemChanged();
    }
}

void FolderModel::fail(const KIO::Job *job)
{
    switch (job->error()) {
    case KIO::ERR_DOES_NOT_EXIST:
    case KIO::ERR_MALFORMED_URL:
        setProblem(u"missing"_s);
        break;
    case KIO::ERR_ACCESS_DENIED:
    case KIO::ERR_CANNOT_ENTER_DIRECTORY:
        setProblem(u"denied"_s);
        break;
    case KIO::ERR_IS_FILE:
        setProblem(u"file"_s);
        break;
    default:
        setProblem(u"failed"_s);
    }
    setLoading(false);
}

void FolderModel::lookForFolder()
{
    if (m_folder.isLocalFile() && !QFileInfo(m_folder.toLocalFile()).isDir()) {
        setProblem(QFileInfo::exists(m_folder.toLocalFile()) ? u"file"_s : u"missing"_s);
    }
}
} // namespace Orla
