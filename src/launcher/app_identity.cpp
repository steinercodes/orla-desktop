#include "app_identity.h"

#include <algorithm>

using namespace Qt::StringLiterals;

namespace Orla
{
namespace
{
template <typename Predicate>
const Application *onlyMatch(const Applications &applications, Predicate matches)
{
    const auto first = std::ranges::find_if(applications, matches);
    if (first == applications.end() || std::any_of(std::next(first), applications.end(), matches)) {
        return nullptr;
    }
    return &*first;
}
} // namespace

const Application *applicationOfWindow(const Applications &applications, const QString &appId)
{
    if (appId.isEmpty()) {
        return nullptr;
    }
    const QString id = appId.endsWith(".desktop"_L1) ? appId : appId + ".desktop"_L1;
    const auto same = [&id](const Application &application) { return application.id == id; };
    const auto sameLetters = [&id](const Application &application) {
        return application.id.compare(id, Qt::CaseInsensitive) == 0;
    };
    const auto sameClass = [&appId](const Application &application) {
        return application.windowClass.compare(appId, Qt::CaseInsensitive) == 0;
    };
    if (const Application *application = onlyMatch(applications, same)) {
        return application;
    }
    if (const Application *application = onlyMatch(applications, sameLetters)) {
        return application;
    }
    return onlyMatch(applications, sameClass);
}

const Application *applicationNamed(const Applications &applications, const QString &entry, const QString &name)
{
    if (const Application *application = applicationOfWindow(applications, entry); application || name.isEmpty()) {
        return application;
    }
    const auto sameName = [&name](const Application &application) {
        return application.name.compare(name, Qt::CaseInsensitive) == 0;
    };
    if (const Application *application = onlyMatch(applications, sameName)) {
        return application;
    }
    if (const Application *application = applicationOfWindow(applications, name)) {
        return application;
    }
    return onlyMatch(applications, [&name](const Application &application) { return application.program == name; });
}
} // namespace Orla
