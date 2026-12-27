#pragma once

#include <QDate>
#include <QMap>
#include <QString>

namespace Orla
{
// Easter Sunday in the Gregorian calendar.
[[nodiscard]] QDate easter(int year);
// The national holidays of Brazil and the days that the design shows with them: O.holidays of design/orla-core.js.
[[nodiscard]] QMap<QDate, QString> holidays(int year);
} // namespace Orla
