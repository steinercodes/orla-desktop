#include "text_search.h"

#include <algorithm>

namespace Orla
{
namespace
{
QString foldedLetters(QStringView letters)
{
    const QString apart = letters.toString().normalized(QString::NormalizationForm_D);
    QString result;
    std::ranges::copy_if(apart, std::back_inserter(result),
                         [](QChar letter) { return letter.category() != QChar::Mark_NonSpacing; });
    return result.toCaseFolded();
}
} // namespace

FoldedText::FoldedText(const QString &text)
{
    m_folded.reserve(text.size());
    m_origins.reserve(text.size() + 1);
    const int length = static_cast<int>(text.size());
    for (int from = 0; from < length;) {
        const QChar letter = text.at(from);
        if (letter.unicode() < 128) {
            m_folded.append(letter.toLower());
            m_origins.append(from);
            ++from;
            continue;
        }
        const int size = letter.isHighSurrogate() && from + 1 < length ? 2 : 1;
        const QString folded = foldedLetters(QStringView(text).sliced(from, size));
        m_folded.append(folded);
        m_origins.resize(m_folded.size(), from);
        from += size;
    }
    m_origins.append(length);
}

QList<TextPart> FoldedText::find(const QString &words) const
{
    const QString wanted = foldedLetters(words);
    QList<TextPart> parts;
    if (wanted.isEmpty()) {
        return parts;
    }
    for (qsizetype at = m_folded.indexOf(wanted); at >= 0; at = m_folded.indexOf(wanted, at)) {
        const int from = m_origins.at(at);
        at += wanted.size();
        // A letter that becomes two, such as "ß", is never cut.
        while (at < m_folded.size() && m_origins.at(at) == m_origins.at(at - 1)) {
            ++at;
        }
        parts.append({.from = from, .length = m_origins.at(at) - from});
    }
    return parts;
}

bool FoldedText::contains(const QString &words) const
{
    return m_folded.contains(foldedLetters(words));
}
} // namespace Orla
