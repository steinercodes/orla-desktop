#pragma once

#include "active_share.h"
#include "notice_messenger.h"

namespace Orla
{
// Everything that is shared is also in the list of notices, where the keyboard reaches the button that ends it: the
// notice on the screen never takes the keyboard.
class SharingNotices : public QObject
{
    Q_OBJECT

public:
    // They have to live longer than this object.
    SharingNotices(NoticeMessenger &messenger, ActiveShares &shares, QObject *parent = nullptr);
};
} // namespace Orla
