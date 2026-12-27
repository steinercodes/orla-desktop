#include "sharing_notices.h"

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
const QString prefix = u"share:"_s;
} // namespace

SharingNotices::SharingNotices(NoticeMessenger &messenger, ActiveShares &shares, QObject *parent) : QObject(parent)
{
    connect(&shares, &ActiveShares::added, this, [&messenger](const ActiveShare &share) {
        messenger.send(prefix + share.id,
                       {.name = u"Orla"_s,
                        .icon = u"video-display"_s,
                        .title = tr("Screen shared"),
                        .body = tr("%1 sees “%2”").arg(share.application, share.source),
                        .actions = {u"stop"_s, tr("Stop")},
                        .hints = {{u"x-orla-only-list"_s, true}, {u"suppress-sound"_s, true}, {u"resident"_s, true}}});
    });
    connect(&shares, &ActiveShares::removed, this,
            [&messenger](const QString &id) { messenger.withdraw(prefix + id); });
    connect(&messenger, &NoticeMessenger::chosen, this, [&shares](const QString &key, const QString &action) {
        if (key.startsWith(prefix) && action == "stop"_L1) {
            shares.stop(key.sliced(prefix.size()));
        }
    });
}
} // namespace Orla
