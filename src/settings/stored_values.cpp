#include "stored_values.h"

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
bool onlyDefaults = false;
}

void useDefaultPreferences()
{
    onlyDefaults = true;
}

bool usesDefaultPreferences()
{
    return onlyDefaults;
}

std::optional<bool> parseBool(const QString &text)
{
    if (text == "true"_L1) {
        return true;
    }
    return text == "false"_L1 ? std::optional(false) : std::nullopt;
}

std::optional<int> parseInt(const QString &text, Range range)
{
    bool valid = false;
    const int value = text.toInt(&valid);
    return valid && range.contains(value) ? std::optional(value) : std::nullopt;
}

std::optional<QString> parseChoice(const QString &text, const QStringList &choices)
{
    return choices.contains(text) ? std::optional(text) : std::nullopt;
}

QString boolText(bool value)
{
    return value ? u"true"_s : u"false"_s;
}
} // namespace Orla
