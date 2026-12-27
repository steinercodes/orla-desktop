#pragma once

#include "notice.h"

#include <QJsonArray>
#include <QList>

namespace Orla
{
// What of a notice goes with it.
enum class NoticeParts : quint8 {
    Kept, // To the next session: pictures and buttons belong to programs that are not there any more.
    All,  // To another program of Orla, at this moment.
};

[[nodiscard]] QJsonArray noticesToJson(const QList<Notice> &notices, NoticeParts parts);
// Nothing in it is trusted. What is damaged, comes twice or is too much stays out, and the texts are clean again.
[[nodiscard]] QList<Notice> noticesFromJson(const QJsonArray &notices, NoticeParts parts);
} // namespace Orla
