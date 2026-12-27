#include "notice_json.h"

#include "notice_text.h"

#include <QJsonObject>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr int longestKey = 200; // Of what is a name for a program and not a text for the person.

QJsonArray actionsToJson(const QList<NoticeAction> &actions)
{
    QJsonArray result;
    for (const NoticeAction &action : actions) {
        result.append(QJsonObject{{u"id"_s, action.id}, {u"name"_s, action.name}});
    }
    return result;
}

QList<NoticeAction> actionsFromJson(const QJsonArray &actions)
{
    QList<NoticeAction> result;
    for (const auto &value : actions) {
        const NoticeAction action{.id = value["id"_L1].toString().left(longestKey),
                                  .name = plainNoticeLine(value["name"_L1].toString(), longestNoticeAction)};
        if (!action.id.isEmpty() && !action.name.isEmpty() && result.size() < mostNoticeActions) {
            result.append(action);
        }
    }
    return result;
}

QJsonObject toJson(const Notice &notice, NoticeParts parts)
{
    QJsonObject object{{u"id"_s, notice.id},
                       {u"sender"_s, notice.sender},
                       {u"application"_s, notice.application},
                       {u"name"_s, notice.name},
                       {u"icon"_s, notice.icon},
                       {u"ownIcon"_s, notice.ownIcon},
                       {u"title"_s, notice.title},
                       {u"body"_s, notice.body},
                       {u"at"_s, notice.at.toUTC().toString(Qt::ISODateWithMs)},
                       {u"read"_s, notice.read},
                       {u"urgent"_s, notice.urgent},
                       {u"lock"_s, notice.lock}};
    if (parts == NoticeParts::All) {
        object.insert(u"picture"_s, notice.picture);
        object.insert(u"actions"_s, actionsToJson(notice.actions));
    }
    return object;
}

Notice fromJson(const QJsonObject &object, NoticeParts parts)
{
    const auto key = [&object](QLatin1StringView name) { return object[name].toString().left(longestKey); };
    const auto line = [&object](QLatin1StringView name) {
        return plainNoticeLine(object[name].toString(), longestNoticeTitle);
    };
    Notice notice{.id = key("id"_L1),
                  .sender = key("sender"_L1),
                  .application = key("application"_L1),
                  .name = line("name"_L1),
                  .icon = key("icon"_L1),
                  .ownIcon = object["ownIcon"_L1].toBool(),
                  .title = line("title"_L1),
                  .body = cleanNotice(object["body"_L1].toString(), longestNoticeBody),
                  .at = QDateTime::fromString(object["at"_L1].toString(), Qt::ISODateWithMs).toLocalTime(),
                  .read = object["read"_L1].toBool(),
                  .urgent = object["urgent"_L1].toBool(),
                  .lock = noticeLock(object["lock"_L1].toString())};
    if (parts == NoticeParts::All) {
        notice.picture = key("picture"_L1);
        notice.actions = actionsFromJson(object["actions"_L1].toArray());
    }
    return notice;
}
} // namespace

QJsonArray noticesToJson(const QList<Notice> &notices, NoticeParts parts)
{
    QJsonArray result;
    for (const Notice &notice : notices) {
        result.append(toJson(notice, parts));
    }
    return result;
}

QList<Notice> noticesFromJson(const QJsonArray &notices, NoticeParts parts)
{
    QList<Notice> result;
    for (const auto &value : notices) {
        if (result.size() == mostNotices) {
            break;
        }
        const Notice notice = fromJson(value.toObject(), parts);
        if (!notice.id.isEmpty() && !notice.title.isEmpty() && notice.at.isValid() &&
            !std::ranges::contains(result, notice.id, &Notice::id)) {
            result.append(notice);
        }
    }
    return result;
}
} // namespace Orla
