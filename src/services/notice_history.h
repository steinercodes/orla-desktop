#pragma once

#include "notice.h"

#include <QObject>
#include <QTimer>

namespace Orla
{
// The notices of before, in a file that only this person can read. Pictures and buttons are not kept: they belong to
// programs that are not there any more.
class NoticeHistory : public QObject
{
    Q_OBJECT

public:
    // Without a file nothing is kept.
    explicit NoticeHistory(QString file, QObject *parent = nullptr);
    ~NoticeHistory() override;

    // Where the session of the person keeps it.
    [[nodiscard]] static QString usualFile();

    // Nothing for a file that is missing or damaged.
    [[nodiscard]] QList<Notice> read() const;
    // A moment later, together with what comes until then. An empty list removes the file at once.
    void write(const QList<Notice> &notices);
    void finish();

private:
    QString m_file;
    QList<Notice> m_waiting;
    QTimer m_timer;
};
} // namespace Orla
