#include "styles.h"

#include <algorithm>
#include <array>

using namespace Qt::StringLiterals;

namespace Orla
{
std::span<const Style> styles()
{
    // Only what differs from the defaults, which are those of the first one.
    static const std::array<Style, 6> all{{
        {.id = u"ilhas"_s, .arrangement = {}, .windowRadius = 16},
        {.id = u"horizonte"_s,
         .arrangement = {.barPosition = u"off"_s,
                         .barStyle = u"full"_s,
                         .dockStyle = u"edge"_s,
                         .dockMagnifies = false,
                         .dockSize = 40,
                         .gap = 6,
                         .buttonStyle = u"flat"_s},
         .windowRadius = 10},
        {.id = u"leme"_s,
         .arrangement = {.barStyle = u"full"_s,
                         .dockPosition = u"left"_s,
                         .dockStyle = u"edge"_s,
                         .dockAlignment = u"start"_s,
                         .dockMagnifies = false,
                         .dockSize = 44,
                         .gap = 6,
                         .buttonSide = u"left"_s,
                         .buttonStyle = u"discs"_s,
                         .titleAlignment = u"center"_s},
         .windowRadius = 12},
        {.id = u"farol"_s,
         .arrangement = {.barPosition = u"off"_s,
                         .dockHides = true,
                         .dockSize = 46,
                         .gap = 14,
                         .titleAlignment = u"center"_s,
                         .desktopIcons = false},
         .windowRadius = 20},
        {.id = u"cais"_s,
         .arrangement = {.barPosition = u"off"_s,
                         .barStyle = u"full"_s,
                         .dockStyle = u"edge"_s,
                         .dockAlignment = u"start"_s,
                         .dockLabels = true,
                         .dockMagnifies = false,
                         .dockSize = 34,
                         .gap = 0,
                         .buttonStyle = u"flat"_s},
         .windowRadius = 4},
        {.id = u"estibordo"_s,
         .arrangement =
             {.barStyle = u"float"_s, .dockPosition = u"right"_s, .dockSize = 46, .gap = 10, .buttonSide = u"left"_s},
         .windowRadius = 18},
    }};
    return all;
}

const Style *findStyle(const QString &id)
{
    const auto all = styles();
    const auto found = std::ranges::find_if(all, [&id](const Style &style) { return style.id == id; });
    return found == all.end() ? nullptr : &*found;
}
} // namespace Orla
