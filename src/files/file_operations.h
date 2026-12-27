#pragma once

#include "file_entry.h"

#include <QObject>
#include <QtQmlIntegration/qqmlintegration.h>

#include <chrono>
#include <memory>
#include <vector>

class KJob;
class QJSEngine;
class QQmlEngine;

namespace Orla
{
class FileQuestions;
class Places;

// What an operation needs to know from the person before it goes on.
struct FileQuestion {
    Q_GADGET
    QML_VALUE_TYPE(fileQuestion)
    Q_PROPERTY(QString kind MEMBER kind)
    Q_PROPERTY(Orla::FileEntry from MEMBER from)
    Q_PROPERTY(Orla::FileEntry to MEMBER to)
    Q_PROPERTY(QString freeName MEMBER freeName)
    Q_PROPERTY(QString reason MEMBER reason)
    Q_PROPERTY(bool canReplace MEMBER canReplace)
    Q_PROPERTY(bool canSkip MEMBER canSkip)
    Q_PROPERTY(bool canRepeat MEMBER canRepeat)
    Q_PROPERTY(bool many MEMBER many)

public:
    QString kind{};     // "conflict" for a name that is taken, "trouble" for something that did not work, or empty.
    FileEntry from{};   // What is on its way.
    FileEntry to{};     // What is already there.
    QString freeName{}; // For both to stay.
    QString reason{};   // Of the trouble.
    bool canReplace = false;
    bool canSkip = false;
    bool canRepeat = false;
    bool many = false; // There may be more questions like this one.

    bool operator==(const FileQuestion &) const = default;
};

// Everything that changes files. It goes on in the background, also after the last window is closed. The work is the
// one of KIO, and the questions and the texts are of Orla (ADR 0018).
class FileOperations : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    // Something is not at its end, also when nobody was told.
    Q_PROPERTY(bool working READ isWorking NOTIFY workingChanged)
    // One that takes long enough to be shown.
    Q_PROPERTY(bool busy READ isBusy NOTIFY progressChanged)
    // "copy", "move", "trash", "restore" or "erase", of the one that began first.
    Q_PROPERTY(QString task READ task NOTIFY progressChanged)
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged) // 0 to 1, or -1 while it is not known.
    Q_PROPERTY(Orla::FileQuestion question READ question NOTIFY questionChanged)

public:
    explicit FileOperations(QObject *parent = nullptr);
    ~FileOperations() override;
    Q_DISABLE_COPY_MOVE(FileOperations)

    [[nodiscard]] bool isWorking() const;
    [[nodiscard]] bool isBusy() const;
    [[nodiscard]] QString task() const;
    [[nodiscard]] double progress() const;
    [[nodiscard]] FileQuestion question() const;

    // To this folder. What comes from there gets another name, as "Nota 2.txt".
    Q_INVOKABLE void copy(const QList<QUrl> &files, const QUrl &folder);
    // What already is there stays as it is.
    Q_INVOKABLE void move(const QList<QUrl> &files, const QUrl &folder);
    Q_INVOKABLE void duplicate(const QList<QUrl> &files);
    Q_INVOKABLE void trash(const QList<QUrl> &files);
    // To where they were. If that folder is gone, to the documents, and restoredElsewhere() tells it.
    Q_INVOKABLE void restore(const QList<Orla::FileEntry> &files);
    // For good. Whoever calls it has already asked the person.
    Q_INVOKABLE void erase(const QList<QUrl> &files);
    Q_INVOKABLE void emptyTrash();
    // They end with made(), with the name that was free.
    Q_INVOKABLE void createFolder(const QUrl &folder, const QString &name);
    Q_INVOKABLE void createText(const QUrl &folder, const QString &name);
    // False when there is nothing to do.
    Q_INVOKABLE bool rename(const QUrl &file, const QString &name);
    // The desktop entry of an application, as a link to the one that is installed.
    Q_INVOKABLE void createShortcut(const QUrl &folder, const QString &application, const QString &name);

    // "both", "replace", "skip", "repeat" or "stop". "always" also answers the next ones of the same operation.
    Q_INVOKABLE void answer(const QString &decision, bool always = false);
    // Of the one that is shown.
    Q_INVOKABLE void cancel();

    // For the tests: how long an operation takes before it is shown.
    void setPatience(std::chrono::milliseconds patience)
    {
        m_patience = patience;
    }

    // Whether these can go there: a folder does not go into itself.
    Q_INVOKABLE [[nodiscard]] static bool canPut(const QList<QUrl> &files, const QUrl &folder);

Q_SIGNALS:
    void workingChanged();
    void progressChanged();
    void questionChanged();
    // They are in the folder where they were wanted.
    void made(const QList<QUrl> &files);
    // One of them, to be named by the person.
    void created(const QUrl &file);
    void trashed(int count);
    void erased();
    void restoredElsewhere(const QString &folder);
    void failed(const QString &reason);
    void shortcutMade();

private:
    struct Work;

    // Nothing of a place of the design is moved or gets another name.
    [[nodiscard]] QList<QUrl> free(const QList<QUrl> &files) const;
    Work &start(KJob *job, const QString &task);
    void finish(KJob *job);

    std::unique_ptr<Places> m_places;
    std::unique_ptr<FileQuestions> m_questions;
    std::vector<std::unique_ptr<Work>> m_works;
    // Most of them end before anybody could read about them.
    std::chrono::milliseconds m_patience{500};
};

// Why it did not work, for a person. "detail" is what KIO tells of it, such as a path.
[[nodiscard]] QString reasonOf(int error, const QString &detail, const QString &whole);
} // namespace Orla
