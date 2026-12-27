#include "app_identity.h"

#include <algorithm>
#include <utility>

using namespace Qt::StringLiterals;

namespace orla::proof {

namespace {

template<typename Predicate>
std::optional<DesktopEntry> uniqueMatch(const QList<DesktopEntry> &entries, Predicate matches)
{
    const auto first = std::find_if(entries.begin(), entries.end(), matches);
    if (first == entries.end() || std::find_if(std::next(first), entries.end(), matches) != entries.end()) {
        return std::nullopt;
    }
    return *first;
}

} // namespace

AppIdentity::AppIdentity(QList<DesktopEntry> entries)
    : m_entries(std::move(entries))
{
}

std::optional<DesktopEntry> AppIdentity::resolve(const QString &appId) const
{
    if (appId.isEmpty()) {
        return std::nullopt;
    }

    const QString entryId = appId.endsWith(".desktop"_L1) ? appId : appId + ".desktop"_L1;
    if (const auto exact = uniqueMatch(m_entries, [&](const DesktopEntry &entry) { return entry.id == entryId; })) {
        return exact;
    }
    if (const auto byCase = uniqueMatch(m_entries, [&](const DesktopEntry &entry) {
            return entry.id.compare(entryId, Qt::CaseInsensitive) == 0;
        })) {
        return byCase;
    }
    return uniqueMatch(m_entries, [&](const DesktopEntry &entry) {
        return entry.startupWmClass.compare(appId, Qt::CaseInsensitive) == 0;
    });
}

} // namespace orla::proof
