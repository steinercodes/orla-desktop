#include "file_questions.h"

#include "file_texts.h"

#include <KFileItem>
#include <KIO/AskUserActionInterface>
#include <KJob>

#include <QFileInfo>

using namespace Qt::StringLiterals;

namespace Orla
{
// Of one job.
class FileQuestions::Asker : public KIO::AskUserActionInterface
{
    Q_OBJECT

public:
    Asker(FileQuestions &questions, KJobUiDelegate *parent)
        : KIO::AskUserActionInterface(parent), m_questions(questions)
    {
    }

    void askUserRename(KJob *job, const QString &, const QUrl &src, const QUrl &dest, KIO::RenameDialog_Options options,
                       KIO::filesize_t sizeSrc, KIO::filesize_t, const QDateTime &, const QDateTime &,
                       const QDateTime &mtimeSrc, const QDateTime &) override
    {
        const bool isFolder = options.testFlag(KIO::RenameDialog_SourceIsDirectory);
        FileEntry from = src.isLocalFile() ? fileEntry(QFileInfo(src.toLocalFile())) : FileEntry();
        if (from.name.isEmpty()) {
            from = {.url = src, .name = dest.fileName(), .modified = mtimeSrc, .size = static_cast<qint64>(sizeSrc)};
            from.kind = isFolder ? u"folder"_s : kindOfType(QString());
        }
        const FileEntry to = fileEntry(QFileInfo(dest.toLocalFile()));
        const QUrl folder = dest.adjusted(QUrl::RemoveFilename);
        const QString name = freeName(dest.fileName(), isFolder, [&folder](const QString &other) {
            const QFileInfo info(folder.toLocalFile() + other);
            return info.exists() || info.isSymLink();
        });
        // KIO only knows it when both have the same path, and would ask again and again.
        const bool isItself = options.testFlag(KIO::RenameDialog_OverwriteItself) ||
                              (src.isLocalFile() && isSameFile(src.toLocalFile(), dest.toLocalFile()));
        const FileQuestion question{.kind = u"conflict"_s,
                                    .from = from,
                                    .to = to,
                                    .freeName = name,
                                    // A folder never takes the place of a file, nor a file the one of a folder.
                                    .canReplace = options.testFlag(KIO::RenameDialog_Overwrite) && !isItself &&
                                                  isFolder == to.isFolder(),
                                    .canSkip = options.testFlag(KIO::RenameDialog_Skip),
                                    .many = options.testFlag(KIO::RenameDialog_MultipleItems)};
        QUrl free = folder;
        free.setPath(folder.path() + name);
        // To join folders and to lose what a file has are not the same answer, although both are "replace" here.
        QString &known = isFolder && to.isFolder() ? m_folders : m_conflicts;
        const auto reply = [this, job = QPointer(job), free, &known](const QString &decision, bool always) {
            if (always) {
                known = decision;
            }
            const KIO::RenameDialog_Result result = decision == "both"_L1      ? KIO::Result_Rename
                                                    : decision == "replace"_L1 ? KIO::Result_Overwrite
                                                    : decision == "skip"_L1    ? KIO::Result_Skip
                                                                               : KIO::Result_Cancel;
            if (job) {
                Q_EMIT askUserRenameResult(result, result == KIO::Result_Rename ? free : QUrl(), job);
            }
        };
        const QString decision = isItself ? u"both"_s : known;
        const bool isPossible = decision == "both"_L1 || (decision == "replace"_L1 && question.canReplace) ||
                                (decision == "skip"_L1 && question.canSkip);
        // KIO is still in the call that asks.
        if (isPossible) {
            QMetaObject::invokeMethod(this, [reply, decision] { reply(decision, false); }, Qt::QueuedConnection);
        } else {
            m_questions.ask(question, job, reply);
        }
    }

    void askUserSkip(KJob *job, KIO::SkipDialog_Options options, const QString &errorText) override
    {
        const auto reply = [this, job = QPointer(job)](const QString &decision, bool always) {
            m_skips = m_skips || (always && decision == "skip"_L1);
            if (job) {
                Q_EMIT askUserSkipResult(decision == "skip"_L1     ? KIO::Result_Skip
                                         : decision == "repeat"_L1 ? KIO::Result_Retry
                                                                   : KIO::Result_Cancel,
                                         job);
            }
        };
        if (m_skips) {
            QMetaObject::invokeMethod(this, [reply] { reply(u"skip"_s, false); }, Qt::QueuedConnection);
            return;
        }
        m_questions.ask({.kind = u"trouble"_s,
                         .reason = errorText,
                         .canSkip = true,
                         .canRepeat = !options.testFlag(KIO::SkipDialog_Hide_Retry),
                         .many = options.testFlag(KIO::SkipDialog_MultipleItems)},
                        job, reply);
    }

    // Orla asks before it calls KIO.
    void askUserDelete(const QList<QUrl> &urls, DeletionType deletionType, ConfirmationType, QWidget *) override
    {
        Q_EMIT askUserDeleteResult(false, urls, deletionType, nullptr);
    }
    // Nothing that Orla asks for leads to one of these. Zero gives up.
    void requestUserMessageBox(MessageDialogType, const QString &, const QString &, const QString &, const QString &,
                               const QString &, const QString &, const QString &, const QString &, QWidget *) override
    {
        QMetaObject::invokeMethod(this, [this] { Q_EMIT messageBoxResult(0); }, Qt::QueuedConnection);
    }
    void askIgnoreSslErrors(const QVariantMap &, QWidget *) override
    {
        QMetaObject::invokeMethod(this, [this] { Q_EMIT askIgnoreSslErrorsResult(0); }, Qt::QueuedConnection);
    }

private:
    FileQuestions &m_questions;
    // The answer to the next ones: for a folder that finds another one, and for everything else.
    QString m_folders;
    QString m_conflicts;
    bool m_skips = false;
};

KJobUiDelegate *FileQuestions::delegateFor(KJob *job)
{
    auto *delegate = new KJobUiDelegate;
    new Asker(*this, delegate);
    connect(job, &KJob::finished, this, [this, job] { forget(job); });
    return delegate; // The job owns it.
}

FileQuestion FileQuestions::current() const
{
    return m_waiting.isEmpty() ? FileQuestion() : m_waiting.head().question;
}

void FileQuestions::ask(const FileQuestion &question, KJob *job,
                        const std::function<void(const QString &, bool)> &answer)
{
    m_waiting.enqueue({.question = question, .job = job, .answer = answer});
    if (m_waiting.size() == 1) {
        Q_EMIT changed();
    }
}

void FileQuestions::answer(const QString &decision, bool always)
{
    if (m_waiting.isEmpty()) {
        return;
    }
    const Asked asked = m_waiting.dequeue();
    Q_EMIT changed();
    asked.answer(decision, always);
}

void FileQuestions::forget(const KJob *job)
{
    const FileQuestion before = current();
    m_waiting.removeIf([job](const Asked &asked) { return asked.job == job || !asked.job; });
    if (current() != before) {
        Q_EMIT changed();
    }
}
} // namespace Orla

#include "file_questions.moc"
