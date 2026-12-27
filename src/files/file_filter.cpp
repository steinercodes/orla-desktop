#include "file_filter.h"

#include <QMimeDatabase>

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// How much of the pattern this letter takes, from a place on: a letter, "?" or "[a-z]". 0 when it does not fit.
qsizetype step(QStringView pattern, qsizetype from, QChar letter)
{
    if (pattern[from] == u'?') {
        return 1;
    }
    const qsizetype end = pattern[from] == u'[' ? pattern.indexOf(u']', from + 2) : -1;
    if (end < 0) {
        return pattern[from] == letter ? 1 : 0;
    }
    qsizetype place = from + 1;
    const bool isInverse = pattern[place] == u'!' || pattern[place] == u'^';
    bool isThere = false;
    for (place += isInverse ? 1 : 0; place < end; ++place) {
        const QChar first = pattern[place];
        if (place + 2 < end && pattern[place + 1] == u'-') {
            place += 2;
        }
        isThere = isThere || (letter >= first && letter <= pattern[place]);
    }
    return isThere != isInverse ? end + 1 - from : 0;
}

// Another program writes the pattern, so this never takes longer than one times the other, as a regular expression
// could.
bool fits(QStringView name, QStringView pattern)
{
    qsizetype at = 0;
    qsizetype star = -1; // The last one, and the letters that it has taken end at "taken".
    qsizetype taken = 0;
    for (qsizetype letter = 0; letter < name.size();) {
        if (at < pattern.size() && pattern[at] == u'*') {
            star = at++;
            taken = letter;
        } else if (const qsizetype next = at < pattern.size() ? step(pattern, at, name[letter]) : 0; next > 0) {
            at += next;
            ++letter;
        } else if (star >= 0) {
            at = star + 1;
            letter = ++taken;
        } else {
            return false;
        }
    }
    return std::ranges::all_of(pattern.sliced(at), [](QChar one) { return one == u'*'; });
}
} // namespace

bool FileFilter::takesAll() const
{
    return (patterns.isEmpty() && types.isEmpty()) || patterns.contains("*"_L1) || types.contains("*/*"_L1);
}

bool FileFilter::takes(const QString &fileName) const
{
    if (takesAll()) {
        return true;
    }
    const QString lower = fileName.toLower();
    if (std::ranges::any_of(patterns, [&lower](const QString &one) { return fits(lower, one.toLower()); })) {
        return true;
    }
    if (types.isEmpty()) {
        return false;
    }
    const QMimeType type = QMimeDatabase().mimeTypeForFile(fileName, QMimeDatabase::MatchExtension);
    return std::ranges::any_of(types, [&type](const QString &wanted) {
        return wanted.endsWith("/*"_L1) ? wanted == "*/*"_L1 || type.name().startsWith(wanted.chopped(1))
                                        : type.inherits(wanted);
    });
}

QString FileFilter::text() const
{
    if (!name.isEmpty()) {
        return name;
    }
    QStringList parts = patterns;
    for (const QString &type : types) {
        const QString comment = QMimeDatabase().mimeTypeForName(type).comment();
        parts.append(comment.isEmpty() ? type : comment);
    }
    return parts.join(u", "_s);
}
} // namespace Orla
