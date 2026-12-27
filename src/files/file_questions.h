#pragma once

#include "file_operations.h"

#include <KJobUiDelegate>

#include <QPointer>
#include <QQueue>

namespace Orla
{
// The questions of every operation, one after the other. KIO asks them through a delegate for each job, where it
// usually finds the dialogs of KDE.
class FileQuestions : public QObject
{
    Q_OBJECT

public:
    using QObject::QObject;

    [[nodiscard]] KJobUiDelegate *delegateFor(KJob *job);
    [[nodiscard]] FileQuestion current() const;
    void answer(const QString &decision, bool always);

Q_SIGNALS:
    void changed();

private:
    struct Asked {
        FileQuestion question;
        QPointer<KJob> job;
        std::function<void(const QString &, bool)> answer;
    };
    class Asker;

    void ask(const FileQuestion &question, KJob *job, const std::function<void(const QString &, bool)> &answer);
    void forget(const KJob *job);

    QQueue<Asked> m_waiting;
};
} // namespace Orla
