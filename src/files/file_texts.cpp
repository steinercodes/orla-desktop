#include "file_texts.h"

#include "storage.h"

#include <QFile>
#include <QFileInfo>
#include <QLocale>
#include <QMimeDatabase>
#include <QRegularExpression>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// Of most file systems, in bytes.
constexpr qsizetype longestName = 255;
} // namespace

QString FileTexts::date(const QDateTime &moment, bool hours24) const
{
    if (!moment.isValid()) {
        return {};
    }
    const QDateTime now = m_now.isValid() ? m_now : QDateTime::currentDateTime();
    const QLocale locale;
    const QString time = locale.toString(moment.time(), hours24 ? u"HH:mm"_s : u"h:mm AP"_s);
    if (moment.date() == now.date()) {
        return tr("Today, %1").arg(time);
    }
    if (moment.date() == now.date().addDays(-1)) {
        return tr("Yesterday, %1").arg(time);
    }
    //: The day, the short name of the month and the year, such as "3 Mar 2026".
    return locale.toString(moment.date(), tr("d MMM yyyy"));
}

QString FileTexts::size(qint64 bytes)
{
    return Storage::text(bytes);
}

QString FileTexts::items(int count)
{
    return tr("%n item(s)", nullptr, count);
}

QDateTime FileTexts::created(const QString &path)
{
    return QFileInfo(path).birthTime();
}

NameParts partsOfName(const QString &name, bool isFolder)
{
    if (isFolder) {
        return {.base = name, .suffix = {}};
    }
    // Also those with two parts, such as ".tar.gz".
    qsizetype length = QMimeDatabase().suffixForFileName(name).size();
    if (length == 0) {
        const qsizetype dot = name.lastIndexOf(u'.');
        length = dot > 0 ? name.size() - dot - 1 : 0;
    }
    // Something like ".profile" has only a name.
    if (length == 0 || length + 1 >= name.size()) {
        return {.base = name, .suffix = {}};
    }
    return {.base = name.chopped(length + 1), .suffix = name.last(length + 1)};
}

int FileTexts::lengthOfBase(const QString &name)
{
    return static_cast<int>(partsOfName(name, false).base.size());
}

bool FileTexts::hasType(const QString &name)
{
    // Some of the known ones are only a number, which is much more often a date or a version.
    return std::ranges::any_of(QMimeDatabase().suffixForFileName(name), [](QChar letter) { return letter.isLetter(); });
}

QString cleanFileName(const QString &name)
{
    static const QRegularExpression control(uR"(\p{Cc}+)"_s);
    // As the prototype does. No file system of Linux has this one in a name.
    const QString result = QString(name).replace(control, u" "_s).replace(u'/', u'-').trimmed();
    if (result == "."_L1 || result == ".."_L1) {
        return {};
    }
    auto [base, suffix] = partsOfName(result, false);
    while (QFile::encodeName(base + suffix).size() > longestName && !base.isEmpty()) {
        base.chop(base.back().isLowSurrogate() ? 2 : 1);
    }
    return base + suffix;
}
} // namespace Orla
