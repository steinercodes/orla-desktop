#include "style_catalog.h"

#include "styles.h"

namespace Orla
{
QStringList StyleCatalog::ids()
{
    QStringList result;
    for (const Style &style : styles()) {
        result.append(style.id);
    }
    return result;
}

Arrangement StyleCatalog::arrangement(const QString &id)
{
    const Style *style = findStyle(id);
    return style ? style->arrangement : Arrangement();
}

int StyleCatalog::windowRadius(const QString &id)
{
    const Style *style = findStyle(id);
    return style ? style->windowRadius : 0;
}

QList<MiniaturePart> StyleCatalog::parts(const Arrangement &arrangement, int windowRadius)
{
    return styleMiniature(arrangement, windowRadius);
}
} // namespace Orla
