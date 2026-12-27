#include "notice_text.h"

#include <QRegularExpression>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
// Those that only a program may want: the text of the person has line breaks and nothing else. The directions that
// force a text to be read backwards could make it show something else than what it says.
bool isUnwanted(QChar character)
{
    const char16_t code = character.unicode();
    return (character.category() == QChar::Other_Control && code != u'\n') || (code >= 0x202A && code <= 0x202E) ||
           (code >= 0x2066 && code <= 0x2069);
}

QString withoutMarks(QString text)
{
    // <br> and <p> are not of the standard, but they are common.
    static const QRegularExpression lines(u"<br\\s*/?>|</p>"_s, QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression marks(u"</?(?:b|i|u|a|p|img)(?:\\s[^<>]*)?/?>"_s,
                                          QRegularExpression::CaseInsensitiveOption);
    text.replace(lines, u"\n"_s);
    text.remove(marks);
    // The last one is what the others are written with.
    static constexpr std::pair<QLatin1StringView, char16_t> names[] = {{"&lt;"_L1, u'<'},   {"&gt;"_L1, u'>'},
                                                                       {"&quot;"_L1, u'"'}, {"&apos;"_L1, u'\''},
                                                                       {"&#39;"_L1, u'\''}, {"&amp;"_L1, u'&'}};
    for (const auto &[name, character] : names) {
        text.replace(name, QChar(character));
    }
    return text;
}

QString shortened(const QString &text, int longest)
{
    if (text.size() <= longest) {
        return text;
    }
    // Not between the two halves of one character.
    const int end = text.at(longest - 2).isHighSurrogate() ? longest - 2 : longest - 1;
    return text.first(end).trimmed() + u'…';
}

// Nobody needs to read all of a text of megabytes. Marks and spaces take room too.
QString beginning(const QString &text, int longest)
{
    return text.first(std::min<qsizetype>(text.size(), qsizetype{8} * longest));
}
} // namespace

QString cleanNotice(QString text, int longest)
{
    text.replace("\r\n"_L1, "\n"_L1);
    text.replace(u'\r', u'\n');
    text.replace(u'\t', u' ');
    text.removeIf(isUnwanted);
    static const QRegularExpression emptyLines(u"\\s*\\n\\s*"_s);
    text.replace(emptyLines, u"\n"_s);
    return shortened(text.trimmed(), longest);
}

QString plainNotice(const QString &text, int longest)
{
    return cleanNotice(withoutMarks(beginning(text, longest)), longest);
}

QString plainNoticeLine(const QString &text, int longest)
{
    return cleanNotice(beginning(text, longest).simplified(), longest);
}

QString noticeLock(const QString &text)
{
    return text == "sender"_L1 || text == "nothing"_L1 ? text : QString();
}
} // namespace Orla
