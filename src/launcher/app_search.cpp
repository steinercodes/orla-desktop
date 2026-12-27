#include "app_search.h"

#include <QCollator>

#include <algorithm>
#include <array>

namespace Orla
{
namespace
{
constexpr int rankCount = 4;

// 0 is the best. The rank count means that it does not match.
int rank(const Application &application, const QString &wanted)
{
    const QString name = folded(application.name);
    if (name.startsWith(wanted)) {
        return 0;
    }
    if (name.contains(u' ' + wanted)) {
        return 1;
    }
    if (name.contains(wanted) || std::ranges::any_of(application.otherNames, [&wanted](const QString &other) {
            return folded(other).contains(wanted);
        })) {
        return 2;
    }
    return folded(application.description).contains(wanted) ? 3 : rankCount;
}
} // namespace

QString folded(const QString &text)
{
    QString result;
    const QString decomposed = text.normalized(QString::NormalizationForm_D);
    result.reserve(decomposed.size());
    std::ranges::copy_if(decomposed, std::back_inserter(result),
                         [](QChar character) { return character.category() != QChar::Mark_NonSpacing; });
    return result.toCaseFolded();
}

void sortApplications(Applications &applications)
{
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    std::ranges::sort(applications, [&collator](const Application &first, const Application &second) {
        const int order = collator.compare(first.name, second.name);
        return order != 0 ? order < 0 : first.ownIcon != second.ownIcon ? first.ownIcon : first.id < second.id;
    });
}

Applications searchApplications(const Applications &applications, const QString &text)
{
    const QString wanted = folded(text.trimmed());
    if (wanted.isEmpty()) {
        return applications;
    }
    std::array<Applications, rankCount> ranks;
    for (const Application &application : applications) {
        if (const int position = rank(application, wanted); position < rankCount) {
            ranks.at(static_cast<std::size_t>(position)).append(application);
        }
    }
    Applications found;
    for (const Applications &group : ranks) {
        found += group;
    }
    return found;
}
} // namespace Orla
