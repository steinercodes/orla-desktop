#pragma once

#include <QJsonArray>
#include <QList>
#include <QString>

namespace orla::proof {

// Values of "lockNotif" in dados/native-profile.json.
enum class NoticeContent { Everything, ApplicationOnly, Nothing };

struct LockPrivacy {
    NoticeContent notices = NoticeContent::ApplicationOnly;
    bool agenda = false;
    bool media = false;
};

struct Notice {
    QString application;
    QString title;
    QString body;
    QString picture; // The icon of the application, never one that came with the notice.
    QString moment;
};

struct SessionContent {
    QList<Notice> notices; // Unread, newest first.
    QString nextEvent;
    QString nextEventTime;
    QString mediaTitle;
    QString mediaArtist;
};

NoticeContent noticeContent(const QString &setting);

// Everything that the lock screen may know, which is another process: what is hidden is not in the result at all.
QJsonArray lockCards(const SessionContent &content, const LockPrivacy &privacy, qsizetype room = 4);

} // namespace orla::proof
