#pragma once

#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>
#include <QtQmlIntegration/qqmlintegration.h>

namespace Orla
{
// A button of a notice. The program that sent it knows what it does.
struct NoticeAction {
    Q_GADGET
    QML_VALUE_TYPE(noticeAction)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString name MEMBER name)

public:
    QString id{};
    QString name{};

    bool operator==(const NoticeAction &) const = default;
};

// Something that a program tells the person. All of its texts are plain.
struct Notice {
    Q_GADGET
    QML_VALUE_TYPE(notice)
    Q_PROPERTY(QString id MEMBER id)
    Q_PROPERTY(QString sender MEMBER sender)
    Q_PROPERTY(QString application MEMBER application)
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString icon MEMBER icon)
    Q_PROPERTY(bool ownIcon MEMBER ownIcon)
    Q_PROPERTY(QString picture MEMBER picture)
    Q_PROPERTY(QString title MEMBER title)
    Q_PROPERTY(QString body MEMBER body)
    Q_PROPERTY(QDateTime at MEMBER at)
    Q_PROPERTY(bool read MEMBER read)
    Q_PROPERTY(bool urgent MEMBER urgent)
    Q_PROPERTY(QString lock MEMBER lock)
    Q_PROPERTY(QList<Orla::NoticeAction> actions MEMBER actions)

public:
    QString id{};
    QString sender{};      // What the preferences call who sent it: see NoticePreferences.
    QString application{}; // Its desktop entry, or empty for a program that is not an installed application.
    QString name{};
    QString icon{};       // Of its application, or of the icon theme when there is none.
    bool ownIcon = false; // "icon" is one of Orla.
    QString picture{};    // Of Notices::picture(), or empty. It changes when the picture does.
    QString title{};
    QString body{};
    QDateTime at{};
    bool read = false;
    bool urgent = false;
    // What its program allows on the lock screen: only the "sender", or "nothing". Empty for what the person chose.
    QString lock{};
    QList<NoticeAction> actions{}; // Only while the program can still answer.

    bool operator==(const Notice &) const = default;
};
} // namespace Orla
