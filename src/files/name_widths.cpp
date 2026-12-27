#include "name_widths.h"

#include <QFontMetricsF>

namespace Orla
{
namespace
{
// The names of a person's other folders do not stay in the memory forever.
constexpr qsizetype mostWidths = 50000;
} // namespace

bool NameWidths::setFont(const QFont &font)
{
    if (font == m_font) {
        return false;
    }
    m_font = font;
    m_widths.clear();
    return true;
}

bool NameWidths::setSize(qreal size)
{
    if (qFuzzyCompare(size, m_size)) {
        return false;
    }
    m_size = size;
    return true;
}

qreal NameWidths::of(const QString &name)
{
    auto known = m_widths.constFind(name);
    if (known == m_widths.constEnd()) {
        if (m_widths.size() >= mostWidths) {
            m_widths.clear();
        }
        known = m_widths.insert(name, static_cast<float>(QFontMetricsF(m_font).horizontalAdvance(name)));
    }
    return m_font.pixelSize() > 0 ? *known * m_size / m_font.pixelSize() : *known;
}
} // namespace Orla
