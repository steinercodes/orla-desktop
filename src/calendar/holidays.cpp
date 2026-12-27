#include "holidays.h"

#include <QCoreApplication>

namespace Orla
{
QDate easter(int year)
{
    // The anonymous Gregorian method, with the names that it gives to its steps.
    const int a = year % 19;
    const int b = year / 100;
    const int c = year % 100;
    const int d = b / 4;
    const int e = b % 4;
    const int f = (b + 8) / 25;
    const int g = (b - f + 1) / 3;
    const int h = (19 * a + b - d - g + 15) % 30;
    const int i = c / 4;
    const int k = c % 4;
    const int l = (32 + 2 * e + 2 * i - h - k) % 7;
    const int m = (a + 11 * h + 22 * l) / 451;
    const int n = h + l - 7 * m + 114;
    return {year, n / 31, n % 31 + 1};
}

QMap<QDate, QString> holidays(int year)
{
    const auto name = [](const char *text) { return QCoreApplication::translate("Orla::Holidays", text); };
    const QDate sunday = easter(year);
    QMap<QDate, QString> all{
        {{year, 1, 1}, name(QT_TRANSLATE_NOOP("Orla::Holidays", "New Year's Day"))},
        {sunday.addDays(-47), name(QT_TRANSLATE_NOOP("Orla::Holidays", "Carnival"))},
        {sunday.addDays(-2), name(QT_TRANSLATE_NOOP("Orla::Holidays", "Good Friday"))},
        {sunday, name(QT_TRANSLATE_NOOP("Orla::Holidays", "Easter"))},
        {{year, 5, 1}, name(QT_TRANSLATE_NOOP("Orla::Holidays", "Labour Day"))},
        {sunday.addDays(60), name(QT_TRANSLATE_NOOP("Orla::Holidays", "Corpus Christi"))},
        {{year, 9, 7}, name(QT_TRANSLATE_NOOP("Orla::Holidays", "Independence of Brazil"))},
        {{year, 10, 12}, name(QT_TRANSLATE_NOOP("Orla::Holidays", "Our Lady of Aparecida"))},
        {{year, 11, 2}, name(QT_TRANSLATE_NOOP("Orla::Holidays", "All Souls' Day"))},
        {{year, 11, 15}, name(QT_TRANSLATE_NOOP("Orla::Holidays", "Proclamation of the Republic"))},
        {{year, 11, 20}, name(QT_TRANSLATE_NOOP("Orla::Holidays", "Black Awareness Day"))},
        {{year, 12, 25}, name(QT_TRANSLATE_NOOP("Orla::Holidays", "Christmas"))},
    };
    // In some years it is the same day as another one.
    const QDate tiradentes(year, 4, 21);
    const QString both = name(QT_TRANSLATE_NOOP("Orla::Holidays", "Tiradentes"));
    all.insert(tiradentes, all.contains(tiradentes) ? QStringLiteral("%1, %2").arg(all[tiradentes], both) : both);
    return all;
}
} // namespace Orla
