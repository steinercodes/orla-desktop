#include "appearance.h"

#include "stored_values.h"

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
constexpr Range glassRange{0, 100};
constexpr Range textScaleRange{85, 135};

const QStringList &themeNames()
{
    static const QStringList names{u"light"_s, u"dark"_s, u"time"_s};
    return names;
}

const QStringList &fontNames()
{
    static const QStringList names{u"onest"_s, u"system"_s, u"serif"_s, u"mono"_s};
    return names;
}

const QStringList &accentNames()
{
    static const QStringList names{u"mare"_s, u"coral"_s, u"sol"_s, u"mata"_s, u"ceu"_s, u"ameixa"_s, u"custom"_s};
    return names;
}

std::optional<QColor> parseColor(const QString &text)
{
    const QColor color = text.startsWith(u'#') && text.size() == 7 ? QColor::fromString(text) : QColor();
    return color.isValid() ? std::optional(color) : std::nullopt;
}
} // namespace

Appearance Appearance::read(const KConfigGroup &group)
{
    const auto text = [&group](const char *key) { return group.readEntry(key, QString()); };
    const Appearance defaults;
    Appearance result;
    // The first versions only stored whether it was dark.
    const QString themeBefore = parseBool(text("Dark")).value_or(false) ? u"dark"_s : defaults.theme;
    result.theme = parseChoice(text("Theme"), themeNames()).value_or(themeBefore);
    result.accent = parseChoice(text("Accent"), accentNames()).value_or(defaults.accent);
    result.customAccent = parseColor(text("CustomAccent")).value_or(defaults.customAccent);
    result.font = parseChoice(text("Font"), fontNames()).value_or(defaults.font);
    result.glass = parseInt(text("Glass"), glassRange).value_or(defaults.glass);
    result.textScale = parseInt(text("TextScale"), textScaleRange).value_or(defaults.textScale);
    result.windowRadius = parseInt(text("WindowRadius"), windowRadiusRange).value_or(defaults.windowRadius);
    result.motion = parseBool(text("Motion")).value_or(defaults.motion);
    result.highContrast = parseBool(text("HighContrast")).value_or(defaults.highContrast);
    result.strongFocus = parseBool(text("StrongFocus")).value_or(defaults.strongFocus);
    result.bigPointer = parseBool(text("BigPointer")).value_or(defaults.bigPointer);
    result.powerSaving = parseBool(text("PowerSaving")).value_or(defaults.powerSaving);
    return result;
}

Entries Appearance::entries() const
{
    return {
        {u"Theme"_s, theme},
        {u"Accent"_s, accent},
        {u"CustomAccent"_s, customAccent.name(QColor::HexRgb)},
        {u"Font"_s, font},
        {u"Glass"_s, QString::number(glass)},
        {u"TextScale"_s, QString::number(textScale)},
        {u"WindowRadius"_s, QString::number(windowRadius)},
        {u"Motion"_s, boolText(motion)},
        {u"HighContrast"_s, boolText(highContrast)},
        {u"StrongFocus"_s, boolText(strongFocus)},
        {u"BigPointer"_s, boolText(bigPointer)},
        {u"PowerSaving"_s, boolText(powerSaving)},
    };
}

bool Appearance::isValid() const
{
    return themeNames().contains(theme) && accentNames().contains(accent) && customAccent.isValid() &&
           fontNames().contains(font) && glassRange.contains(glass) && textScaleRange.contains(textScale) &&
           windowRadiusRange.contains(windowRadius);
}
} // namespace Orla
