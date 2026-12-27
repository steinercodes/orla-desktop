#include "file_operations.h"

#include "file_questions.h"
#include "file_texts.h"
#include "places.h"

#include <KIO/CopyJob>
#include <KIO/DeleteJob>
#include <KIO/EmptyTrashJob>
#include <KIO/MkdirJob>
#include <KIO/SimpleJob>
#include <KIO/StoredTransferJob>
#include <KService>

#include <QDir>
#include <QFileInfo>
#include <QMap>
#include <QSet>
#include <QStandardPaths>
#include <QTimer>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
bool isThere(const QString &path)
{
    const QFileInfo info(path);
    return info.exists() || info.isSymLink();
}

QUrl inside(const QUrl &folder, const QString &name)
{
    return QUrl::fromLocalFile(QDir(folder.toLocalFile()).filePath(name));
}

// The first name for it that nobody has in this folder.
QString nameIn(const QUrl &folder, const QString &name, bool isFolder)
{
    return freeName(name, isFolder,
                    [&folder](const QString &other) { return isThere(inside(folder, other).toLocalFile()); });
}

QUrl parentOf(const QUrl &file)
{
    return file.adjusted(QUrl::StripTrailingSlash).adjusted(QUrl::RemoveFilename | QUrl::StripTrailingSlash);
}

// A search finds a folder and also what is inside of it. The folder takes that along, and KIO would not find it
// anymore.
QList<QUrl> withoutInner(const QList<QUrl> &files)
{
    const QSet<QUrl> all(files.cbegin(), files.cend());
    QList<QUrl> result;
    std::ranges::copy_if(files, std::back_inserter(result), [&all](const QUrl &file) {
        for (QUrl folder = parentOf(file); !folder.path().isEmpty() && folder.path() != "/"_L1;
             folder = parentOf(folder)) {
            if (all.contains(folder)) {
                return false;
            }
        }
        return true;
    });
    return result;
}
} // namespace

QString reasonOf(int error, const QString &detail, const QString &whole)
{
    const QString name = detail.startsWith(u'/') ? QFileInfo(detail).fileName() : detail;
    switch (error) {
    case KIO::ERR_ACCESS_DENIED:
    case KIO::ERR_WRITE_ACCESS_DENIED:
    case KIO::ERR_CANNOT_ENTER_DIRECTORY:
    case KIO::ERR_CANNOT_OPEN_FOR_WRITING:
    case KIO::ERR_CANNOT_OPEN_FOR_READING:
    case KIO::ERR_CANNOT_MKDIR:
    case KIO::ERR_CANNOT_DELETE:
    case KIO::ERR_CANNOT_RMDIR:
        return FileOperations::tr("You do not have permission for “%1”").arg(name);
    case KIO::ERR_DISK_FULL:
        return FileOperations::tr("There is not enough space on this disc");
    case KIO::ERR_DOES_NOT_EXIST:
        return name.contains(QChar::ReplacementCharacter)
                   ? FileOperations::tr("Orla cannot read the name of “%1”, which another system wrote").arg(name)
                   : FileOperations::tr("“%1” is not there anymore").arg(name);
    case KIO::ERR_FILE_ALREADY_EXIST:
    case KIO::ERR_DIR_ALREADY_EXIST:
        return FileOperations::tr("There already is something called “%1”").arg(name);
    case KIO::ERR_CYCLIC_COPY:
    case KIO::ERR_CANNOT_MOVE_INTO_ITSELF:
        return FileOperations::tr("A folder does not fit inside of itself");
    case KIO::ERR_TRASH_FILE_TOO_LARGE:
        // Here KIO tells a whole sentence, and no name.
        return FileOperations::tr("This does not fit in the trash. To erase it for good, use Shift+Delete in Files");
    default:
        // In the language of the person too, by KIO.
        return whole;
    }
}

struct FileOperations::Work {
    KJob *job = nullptr;
    QString task;
    bool isShown = false;
    QTimer shown;
    QList<QUrl> made;
};

FileOperations::FileOperations(QObject *parent)
    : QObject(parent), m_places(std::make_unique<Places>()), m_questions(std::make_unique<FileQuestions>())
{
    connect(m_questions.get(), &FileQuestions::changed, this, &FileOperations::questionChanged);
}

// The jobs go on: each of them keeps the program open until it ends.
FileOperations::~FileOperations()
{
    for (const auto &work : m_works) {
        work->job->disconnect(this);
    }
}

bool FileOperations::isWorking() const
{
    return !m_works.empty();
}

bool FileOperations::isBusy() const
{
    return std::ranges::any_of(m_works, &Work::isShown);
}

QString FileOperations::task() const
{
    const auto shown = std::ranges::find_if(m_works, &Work::isShown);
    return shown == m_works.end() ? QString() : (*shown)->task;
}

double FileOperations::progress() const
{
    const auto shown = std::ranges::find_if(m_works, &Work::isShown);
    if (shown == m_works.end() || (*shown)->job->percent() == 0) {
        return -1;
    }
    return static_cast<double>((*shown)->job->percent()) / 100;
}

FileQuestion FileOperations::question() const
{
    return m_questions->current();
}

void FileOperations::answer(const QString &decision, bool always)
{
    m_questions->answer(decision, always);
}

void FileOperations::cancel()
{
    const auto shown = std::ranges::find_if(m_works, &Work::isShown);
    if (shown != m_works.end()) {
        (*shown)->job->kill(KJob::EmitResult);
    }
}

FileOperations::Work &FileOperations::start(KJob *job, const QString &task)
{
    job->setUiDelegate(m_questions->delegateFor(job));
    Work &work = *m_works.emplace_back(std::make_unique<Work>());
    work.job = job;
    work.task = task;
    work.shown.setSingleShot(true);
    connect(&work.shown, &QTimer::timeout, this, [this, &work] {
        work.isShown = true;
        Q_EMIT progressChanged();
    });
    work.shown.start(m_patience);
    if (m_works.size() == 1) {
        Q_EMIT workingChanged();
    }
    connect(job, &KJob::percentChanged, this, [this, &work] {
        if (work.isShown) {
            Q_EMIT progressChanged();
        }
    });
    connect(job, &KJob::result, this, &FileOperations::finish);
    if (auto *copying = qobject_cast<KIO::CopyJob *>(job)) {
        // Only what was asked for, and not everything inside of it.
        const QUrl folder = copying->destUrl();
        const auto add = [&work, folder](KIO::Job *, const QUrl &, const QUrl &to) {
            if (parentOf(to).matches(folder, QUrl::StripTrailingSlash) ||
                to.matches(folder, QUrl::StripTrailingSlash)) {
                work.made.append(to);
            }
        };
        connect(copying, &KIO::CopyJob::copyingDone, this, add);
        connect(copying, &KIO::CopyJob::copyingLinkDone, this,
                [add](KIO::Job *one, const QUrl &from, const QString &, const QUrl &to) { add(one, from, to); });
    }
    return work;
}

void FileOperations::finish(KJob *job)
{
    const auto found = std::ranges::find(m_works, job, &Work::job);
    if (found == m_works.end()) {
        return;
    }
    const std::unique_ptr<Work> work = std::move(*found);
    m_works.erase(found);
    if (m_works.empty()) {
        Q_EMIT workingChanged();
    }
    if (work->isShown) {
        Q_EMIT progressChanged();
    }
    // Also after an error: some of them are there.
    if (!work->made.isEmpty() && work->task != "trash"_L1) {
        Q_EMIT made(work->made);
    }
    if (job->error() != KJob::NoError && job->error() != KIO::ERR_USER_CANCELED) {
        Q_EMIT failed(reasonOf(job->error(), job->errorText(), job->errorString()));
    }
}

QList<QUrl> FileOperations::free(const QList<QUrl> &files) const
{
    QList<QUrl> result;
    std::ranges::copy_if(files, std::back_inserter(result),
                         [this](const QUrl &file) { return !file.isEmpty() && !m_places->isPlace(file); });
    return result;
}

bool FileOperations::canPut(const QList<QUrl> &files, const QUrl &folder)
{
    return !files.isEmpty() && std::ranges::none_of(files, [&folder](const QUrl &file) {
        return file.matches(folder, QUrl::StripTrailingSlash) || file.isParentOf(folder);
    });
}

void FileOperations::copy(const QList<QUrl> &files, const QUrl &folder)
{
    if (files.isEmpty()) {
        return;
    }
    if (!canPut(files, folder)) {
        Q_EMIT failed(reasonOf(KIO::ERR_CYCLIC_COPY, {}, {}));
        return;
    }
    start(KIO::copy(files, folder, KIO::HideProgressInfo), u"copy"_s);
}

void FileOperations::move(const QList<QUrl> &files, const QUrl &folder)
{
    QList<QUrl> moving = withoutInner(free(files));
    // Also when the folder has two paths, because of a link.
    moving.removeIf([&folder](const QUrl &file) {
        const QUrl from = parentOf(file);
        return from.matches(folder, QUrl::StripTrailingSlash) ||
               (from.isLocalFile() && QFileInfo(from.toLocalFile()) == QFileInfo(folder.toLocalFile()));
    });
    if (moving.isEmpty()) {
        return;
    }
    if (!canPut(moving, folder)) {
        Q_EMIT failed(reasonOf(KIO::ERR_CANNOT_MOVE_INTO_ITSELF, {}, {}));
        return;
    }
    start(KIO::move(moving, folder, KIO::HideProgressInfo), u"move"_s);
}

void FileOperations::duplicate(const QList<QUrl> &files)
{
    // Into the folder where each of them is, which gives it another name.
    QMap<QUrl, QList<QUrl>> all;
    for (const QUrl &file : free(files)) {
        all[parentOf(file)].append(file);
    }
    for (const auto &[folder, copying] : all.asKeyValueRange()) {
        start(KIO::copy(copying, folder, KIO::HideProgressInfo), u"copy"_s);
    }
}

void FileOperations::trash(const QList<QUrl> &files)
{
    const QList<QUrl> leaving = withoutInner(free(files));
    if (leaving.isEmpty()) {
        return;
    }
    KJob *job = KIO::trash(leaving, KIO::HideProgressInfo);
    connect(job, &KJob::result, this, [this, job, count = leaving.size()] {
        if (job->error() == KJob::NoError) {
            Q_EMIT trashed(static_cast<int>(count));
        }
    });
    start(job, u"trash"_s);
}

void FileOperations::restore(const QList<FileEntry> &files)
{
    for (const FileEntry &file : files) {
        QUrl folder = QUrl::fromLocalFile(QFileInfo(file.path).path());
        if (file.path.isEmpty() || !QFileInfo(folder.toLocalFile()).isDir()) {
            const QUrl documents = m_places->folder(u"documents"_s);
            folder = documents.isEmpty() ? Places::home() : documents;
            Q_EMIT restoredElsewhere(m_places->nameOf(folder));
        }
        const QString name = file.path.isEmpty() ? file.name : QFileInfo(file.path).fileName();
        const QUrl to = inside(folder, nameIn(folder, name, file.isFolder()));
        start(KIO::moveAs(file.url, to, KIO::HideProgressInfo), u"restore"_s);
    }
}

void FileOperations::erase(const QList<QUrl> &files)
{
    const QList<QUrl> leaving = free(files);
    if (leaving.isEmpty()) {
        return;
    }
    KJob *job = KIO::del(leaving, KIO::HideProgressInfo);
    connect(job, &KJob::result, this, [this, job] {
        if (job->error() == KJob::NoError) {
            Q_EMIT erased();
        }
    });
    start(job, u"erase"_s);
}

void FileOperations::emptyTrash()
{
    KJob *job = KIO::emptyTrash();
    connect(job, &KJob::result, this, [this, job] {
        if (job->error() == KJob::NoError) {
            Q_EMIT erased();
        }
    });
    start(job, u"erase"_s);
}

void FileOperations::createFolder(const QUrl &folder, const QString &name)
{
    const QUrl made = inside(folder, nameIn(folder, name, true));
    KJob *job = KIO::mkdir(made);
    connect(job, &KJob::result, this, [this, job, made] {
        if (job->error() == KJob::NoError) {
            Q_EMIT created(made);
        }
    });
    start(job, u"copy"_s);
}

void FileOperations::createText(const QUrl &folder, const QString &name)
{
    const QUrl made = inside(folder, nameIn(folder, name, false));
    KJob *job = KIO::storedPut(QByteArray(), made, -1, KIO::HideProgressInfo);
    connect(job, &KJob::result, this, [this, job, made] {
        if (job->error() == KJob::NoError) {
            Q_EMIT created(made);
        }
    });
    start(job, u"copy"_s);
}

void FileOperations::createShortcut(const QUrl &folder, const QString &application, const QString &name)
{
    const KService::Ptr service = KService::serviceByStorageId(application);
    const QString entry =
        service ? QStandardPaths::locate(QStandardPaths::ApplicationsLocation, service->entryPath()) : QString();
    const QString source = service && QFileInfo(service->entryPath()).isAbsolute() ? service->entryPath() : entry;
    if (source.isEmpty()) {
        Q_EMIT failed(reasonOf(KIO::ERR_DOES_NOT_EXIST, name, {}));
        return;
    }
    const QUrl made = inside(folder, nameIn(folder, cleanFileName(name) + ".desktop"_L1, false));
    KJob *job = KIO::symlink(source, made, KIO::HideProgressInfo);
    connect(job, &KJob::result, this, [this, job, made] {
        if (job->error() == KJob::NoError) {
            Q_EMIT shortcutMade();
            Q_EMIT this->made({made});
        }
    });
    start(job, u"copy"_s);
}

bool FileOperations::rename(const QUrl &file, const QString &name)
{
    const QFileInfo info(file.toLocalFile());
    QString wanted = cleanFileName(name);
    // A shortcut is shown without the end of its name.
    if (!wanted.isEmpty() && fileEntry(info).kind == "application"_L1) {
        wanted += ".desktop"_L1;
    }
    if (wanted.isEmpty() || wanted == info.fileName() || free({file}).isEmpty()) {
        return false;
    }
    const QUrl folder = parentOf(file);
    // Some file systems do not see the case of a name. A file may also have two names that are not that.
    const bool isItself = wanted.compare(info.fileName(), Qt::CaseInsensitive) == 0 &&
                          isSameFile(info.filePath(), inside(folder, wanted).toLocalFile());
    const QUrl to = inside(folder, isItself ? wanted : nameIn(folder, wanted, info.isDir()));
    KJob *job = KIO::rename(file, to, KIO::HideProgressInfo);
    connect(job, &KJob::result, this, [this, job, to] {
        if (job->error() == KJob::NoError) {
            Q_EMIT made({to});
        }
    });
    start(job, u"move"_s);
    return true;
}
} // namespace Orla
