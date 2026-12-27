#pragma once

#include <QFont>
#include <QHash>
#include <QString>

namespace Orla
{
// How long the names of files are, for lists that know the place of all of them and draw only those that are seen.
class NameWidths
{
public:
    // "size" is the one that is seen: Label draws a text at about twice its size and reduces it. Returns whether
    // something changed.
    bool setFont(const QFont &font);
    bool setSize(qreal size);
    [[nodiscard]] const QFont &font() const
    {
        return m_font;
    }
    [[nodiscard]] qreal size() const
    {
        return m_size;
    }
    [[nodiscard]] qreal of(const QString &name);

private:
    QFont m_font;
    qreal m_size = 12.5;
    // In the size of the font.
    QHash<QString, float> m_widths;
};
} // namespace Orla
