#include "lock_cards.h"

#include <QCoreApplication>
#include <QJsonObject>

using namespace Qt::StringLiterals;

namespace orla::proof {

NoticeContent noticeContent(const QString &setting)
{
    if (setting == "all"_L1) {
        return NoticeContent::Everything;
    }
    // A setting that is not understood must not show more than the default.
    return setting == "none"_L1 ? NoticeContent::Nothing : NoticeContent::ApplicationOnly;
}

QJsonArray lockCards(const SessionContent &content, const LockPrivacy &privacy, qsizetype room)
{
    QJsonArray cards;
    const bool media = privacy.media && !content.mediaTitle.isEmpty();
    const bool agenda = privacy.agenda && !content.nextEvent.isEmpty();

    if (privacy.notices != NoticeContent::Nothing) {
        const qsizetype left = qMax<qsizetype>(0, room - (media ? 1 : 0) - (agenda ? 1 : 0));
        for (const Notice &notice : content.notices.first(qMin(left, content.notices.size()))) {
            QJsonObject card{{u"picture"_s, notice.picture}, {u"moment"_s, notice.moment}};
            if (privacy.notices == NoticeContent::Everything) {
                card.insert(u"title"_s, notice.title);
                card.insert(u"body"_s, notice.body);
            } else {
                card.insert(u"title"_s, notice.application);
                card.insert(u"body"_s, QCoreApplication::translate("LockCards", "Novo aviso"));
            }
            cards.append(card);
        }
    }
    if (agenda && cards.size() < room) {
        cards.append(QJsonObject{{u"title"_s, content.nextEvent}, {u"body"_s, content.nextEventTime},
                                 {u"symbol"_s, u"calendar"_s}});
    }
    if (media && cards.size() < room) {
        cards.append(QJsonObject{{u"title"_s, content.mediaTitle}, {u"body"_s, content.mediaArtist},
                                 {u"symbol"_s, u"music"_s}});
    }
    return cards;
}

} // namespace orla::proof
